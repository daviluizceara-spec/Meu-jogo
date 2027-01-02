#pragma once
#include <SDL2/SDL.h>
#include "interface.h"
#include <emmintrin.h>
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
extern const unsigned char labels[];
#ifdef _WIN32
extern const unsigned char filmStart[], filmEnd[], prologueStart[], prologueEnd[];
asm(".section .rdata,\"dr\"\nfilmStart:\n.incbin \"video/Abertura_final.mp4\"\nfilmEnd:\nprologueStart:\n.incbin \"video/Abertura_Prologo.mp4\"\nprologueEnd:");
#else
asm(".section .rodata");
#endif
asm("labels:\n.incbin \"video/labels.bin\"\n.text");
}

// Independent cursors let AAC stay ahead of the device without a queue of video frames.
struct FilmTrack {
    AVFormatContext *source = nullptr;
    AVIOContext *io = nullptr;
    AVCodecContext *decoder = nullptr;
    AVPacket *packet = av_packet_alloc();
    AVFrame *frame = av_frame_alloc();
    int index = -1;
    int64_t offset = 0, size = 0;
    FILE *file = nullptr;
#ifdef _WIN32
    const unsigned char *memory=nullptr;
#endif
    bool draining = false;
    ~FilmTrack() {
        av_packet_free(&packet);
        av_frame_free(&frame);
        avcodec_free_context(&decoder);
        avformat_close_input(&source);
        if (io)
            av_freep(&io->buffer);
        avio_context_free(&io);
        if (file)
            fclose(file);
    }
    static int read(void *user, uint8_t *dst, int n) {
        auto &s = *(FilmTrack *)user;
        if (s.offset >= s.size)
            return AVERROR_EOF;
        if (n > s.size - s.offset)
            n = int(s.size - s.offset);
#ifdef _WIN32
        memcpy(dst, s.memory + s.offset, n);
#else
        n = int(fread(dst, 1, n, s.file));
        if (!n)
            return AVERROR(EIO);
#endif
        s.offset += n;
        return n;
    }
    static int64_t seek(void *user, int64_t pos, int mode) {
        auto &s = *(FilmTrack *)user;
        mode &= ~AVSEEK_FORCE;
        if (mode == AVSEEK_SIZE)
            return s.size;
        int64_t base = mode == SEEK_SET ? 0 : mode == SEEK_CUR ? s.offset : s.size;
        if (pos < -base || pos > s.size - base)
            return AVERROR(EINVAL);
#ifndef _WIN32
        if (fseek(s.file, long(base + pos), SEEK_SET))
            return AVERROR(EIO);
#endif
        return s.offset = base + pos;
    }
    bool open(AVMediaType type,bool prologue=false) {
#ifdef _WIN32
        memory = prologue ? prologueStart : filmStart;
        size = uintptr_t(prologue?prologueEnd:filmEnd)-uintptr_t(memory);
#else
#ifdef PS4
        file = fopen(prologue?"/app0/video/Abertura_Prologo.mp4":"/app0/video/Abertura_final.mp4", "rb");
#else
        file = fopen(prologue?"video/Abertura_Prologo.mp4":"video/Abertura_final.mp4", "rb");
#endif
        if (!file || fseek(file, 0, SEEK_END))
            return false;
        size = ftell(file);
        rewind(file);
#endif
        source = avformat_alloc_context();
        if (!packet || !frame || !source || size <= 0)
            return false;
        auto *buf = (uint8_t *)av_malloc(65536);
        if (!buf)
            return false;
        io = avio_alloc_context(buf, 65536, 0, this, read, nullptr, seek);
        if (!io) {
            av_free(buf);
            return false;
        }
        source->pb = io;
        source->flags |= AVFMT_FLAG_CUSTOM_IO;
        if (avformat_open_input(&source, nullptr, av_find_input_format("mov"), nullptr) < 0)
            return false;
        for (unsigned i = 0; i < source->nb_streams; i++) {
            auto *stream = source->streams[i];
            auto *par = stream->codecpar;
            if (par->codec_type != type) {
                stream->discard = AVDISCARD_ALL;
                continue;
            }
            index = int(i);
            auto *codec = avcodec_find_decoder(par->codec_id);
            if (!codec || !(decoder = avcodec_alloc_context3(codec)) ||
                avcodec_parameters_to_context(decoder, par) < 0)
                return false;
            decoder->pkt_timebase = stream->time_base;
            if (avcodec_open2(decoder, codec, nullptr) < 0)
                return false;
        }
        return index >= 0;
    }
    double time() const { return frame->best_effort_timestamp * av_q2d(source->streams[index]->time_base); }
    bool next() {
        for (;;) {
            int result = avcodec_receive_frame(decoder, frame);
            if (!result)
                return true;
            if (result != AVERROR(EAGAIN) || draining)
                return false;
            for (;;) {
                int status = av_read_frame(source, packet);
                if (status < 0) {
                    draining = true;
                    if (avcodec_send_packet(decoder, nullptr) < 0)
                        return false;
                    break;
                }
                bool wanted = packet->stream_index == index;
                if (wanted)
                    status = avcodec_send_packet(decoder, packet);
                av_packet_unref(packet);
                if (status < 0)
                    return false;
                if (wanted)
                    break;
            }
        }
    }
    // Limited-range BT.709, Q13 coefficients. Match the signed per-term
    // rounding of the x86 FFmpeg reference. Both target CPUs support SSE2.
    static __m128i term(__m128i samples, int center, int coefficient) {
        auto delta = _mm_sub_epi16(samples, _mm_set1_epi16(center));
        return _mm_mulhi_epi16(_mm_slli_epi16(delta, 3), _mm_set1_epi16(coefficient));
    }
    static __m128i chroma(const uint8_t *p) {
        int group;
        memcpy(&group, p, sizeof group);
        auto bytes = _mm_cvtsi32_si128(group);
        return _mm_unpacklo_epi8(_mm_unpacklo_epi8(bytes, bytes), _mm_setzero_si128());
    }
    bool rgb(unsigned *dst) {
        static_assert(width % 8 == 0, "Convert complete groups of eight pixels");
        if (frame->width != width || frame->height != height || frame->format != AV_PIX_FMT_YUV420P ||
            frame->color_range == AVCOL_RANGE_JPEG ||
            (frame->colorspace != AVCOL_SPC_BT709 && frame->colorspace != AVCOL_SPC_UNSPECIFIED))
            return false;
        for (int row = 0; row < height; ++row) {
            auto y = frame->data[0] + row * frame->linesize[0];
            auto u = frame->data[1] + (row / 2) * frame->linesize[1];
            auto v = frame->data[2] + (row / 2) * frame->linesize[2];
            for (int x = 0; x < width; x += 8, dst += 8) {
                auto bytes = _mm_loadl_epi64(reinterpret_cast<const __m128i *>(y + x));
                auto luma = term(_mm_unpacklo_epi8(bytes, _mm_setzero_si128()), 16, 9539);
                auto cb = chroma(u + x / 2), cr = chroma(v + x / 2);
                auto red = _mm_add_epi16(luma, term(cr, 128, 14686));
                auto blue = _mm_add_epi16(luma, term(cb, 128, 17305));
                auto green = _mm_add_epi16(luma, _mm_add_epi16(term(cb, 128, -1747), term(cr, 128, -4366)));
                auto bg = _mm_unpacklo_epi8(_mm_packus_epi16(blue, blue), _mm_packus_epi16(green, green));
                auto ra = _mm_unpacklo_epi8(_mm_packus_epi16(red, red), _mm_set1_epi8(-1));
                _mm_storeu_si128(reinterpret_cast<__m128i *>(dst), _mm_unpacklo_epi16(bg, ra));
                _mm_storeu_si128(reinterpret_cast<__m128i *>(dst + 4), _mm_unpackhi_epi16(bg, ra));
            }
        }
        return true;
    }
};

// Callback and producer share this half-second ring under the SDL device lock.
struct FilmAudio {
    static constexpr int capacity = 24000;
    int16_t pcm[capacity * 2];
    int played = 0, written = 0, underruns = 0;
    bool eof = false;
    int fade = -1;
    void mix(int16_t *out, int count) {
        if (!eof && played + count > written)
            ++underruns;
        for (int i = 0; i < count; i++) {
            int k = (played + i) % capacity * 2;
            float gain = fade < 0 ? 1.f : fade / 2880.f;
            if (fade > 0)
                --fade;
            *out++ = played + i < written ? int16_t(gain * pcm[k]) : 0;
            *out++ = played + i < written ? int16_t(gain * pcm[k + 1]) : 0;
        }
        played += count;
    }
    int clock(SDL_AudioDeviceID device, FilmTrack &audio) {
        SDL_LockAudioDevice(device);
        int now = played;
        SDL_UnlockAudioDevice(device);
        while (!eof && written - now < 16000) {
            if (!audio.next()) {
                SDL_LockAudioDevice(device);
                eof = true;
                SDL_UnlockAudioDevice(device);
                break;
            }
            auto *f = audio.frame;
            if (f->format != AV_SAMPLE_FMT_FLTP || f->sample_rate != 48000 || f->ch_layout.nb_channels != 2 ||
                f->nb_samples > 2048)
                return -1;
            int at = int(llround(audio.time() * 48000));
            if (at > now + capacity - f->nb_samples)
                return -1;
            SDL_LockAudioDevice(device);
            while (written < at) {
                int k = written++ % capacity * 2;
                pcm[k] = pcm[k + 1] = 0;
            }
            for (int j = 0; j < f->nb_samples; j++) {
                if (at + j < written)
                    continue;
                int k = written++ % capacity * 2;
                for (int c = 0; c < 2; c++)
                    pcm[k + c] = int16_t(limit(((float *)f->data[c])[j], -1, 1) * 32767);
            }
            SDL_UnlockAudioDevice(device);
        }
        return now;
    }
};

struct FilmText {
    static void line(unsigned *dst, int id, int cy, float alpha, unsigned color = 0xfffff6e5) {
        auto p = labels;
        int w, h;
        for (;;) {
            w = p[0] + 256 * p[1];
            h = p[2] + 256 * p[3];
            p += 4;
            if (!id--)
                break;
            p += w * h;
        }
        for (int y = 0; y < h; y++) {
            auto d = dst + (cy - h / 2 + y) * width + (width - w) / 2;
            for (int x = 0; x < w; x++, p++)
                d[x] = blend2(d[x], color, unsigned(*p * alpha));
        }
    }
    static void shade(unsigned *dst, int start, int end, float opacity) {
        for (int y = start; y < end; y++) {
            float ramp = Motion::ease((y - start) / 65.f) * Motion::ease((end - y) / 65.f);
            unsigned a = unsigned(ramp * opacity * 256);
            for (int x = 0; x < width; x++) {
                auto &pixel = dst[y * width + x];
                pixel = blend2(pixel, 0xff090813, a);
            }
        }
    }
    static void caption(unsigned *dst, double t) {
        // Inhale before each onset, hold the translation through the vocal tail.
        const double in[] = {2.02, 6.10, 19.75}, out[] = {5.23, 9.30, 21.86};
        for (int i = 0; i < 3; i++)
            if (t >= in[i] && t < out[i]) {
                float a = Motion::ease(float((t - in[i]) / .17)) * Motion::ease(float((out[i] - t) / .29));
                shade(dst, 795, 1065, .70f * a);
                const char *dialog[]={"Aethor, evar sela.","Entidade primordial, permaneça em silêncio.",
                "Lumea, oren vara.","Alma, preserve a memória.","Ne narei.","Não desperte!"};
                Interface::Canvas ui{dst};
                ui.center(Interface::Body,910,dialog[i*2],Interface::bright,int(255*a));
                ui.center(Interface::Menu,978,dialog[i*2+1],0xfff6e5,int(255*a));
            }
    }
};
