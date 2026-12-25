#pragma once
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdint.h>
#include "data.h"
struct Sound {
    static constexpr int length = 17280;
    int16_t clips[2][length]{};
    struct Voice {
        int sound, offset, pitch, gain;
    };
    Voice voices[8]{};
    unsigned next = 0;
    SDL_AudioDeviceID device = 0;
    ~Sound() {
        if (device)
            SDL_CloseAudioDevice(device);
    }
    bool load() {
        for (int i = 0; i < 2; ++i) {
            const char *path = i ? "audio/impact.pcm" : "audio/whoosh.pcm";
#ifdef PS4
            path = i ? "/app0/audio/impact.pcm" : "/app0/audio/whoosh.pcm";
#endif
            Data f(path);
            if (!f.read(clips[i], sizeof clips[i]))
                return false;
        }
        return true;
    }
    void trigger(int mask, int volume) {
        if (!mask)
            return;
        if (device)
            SDL_LockAudioDevice(device);
        const int pitch[] = {256, 309, 214, 256, 182, 151, 365};
        for (int i = 0; i < 7; ++i)
            if (mask & (1 << i))
                voices[next++ % 8] = {i == 3 || i == 5, 0, pitch[i],
                                      volume * (i >= 4   ? 62
                                                : i == 3 ? 80
                                                         : 94)};
        if (device)
            SDL_UnlockAudioDevice(device);
    }
    void mixFrames(int16_t *out, int count) {
        for (int i = 0; i < count; i++) {
            int value = 0;
            for (auto &v : voices)
                if (v.gain) {
                    value += clips[v.sound][v.offset >> 8] * v.gain / 10000;
                    v.offset += v.pitch;
                    if (v.offset >= length * 256)
                        v.gain = 0;
                }
            out[i * 2] = out[i * 2 + 1] = int16_t(value > 32767 ? 32767 : value < -32768 ? -32768 : value);
        }
    }
    static void SDLCALL render(void *user, Uint8 *out, int len) {
        ((Sound *)user)->mixFrames((int16_t *)out, len / 4);
    }
    bool start() {
        if (!load() || SDL_InitSubSystem(SDL_INIT_AUDIO))
            return false;
        SDL_AudioSpec want{}, got{};
        want.freq = 48000;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 512;
        want.callback = render;
        want.userdata = this;
        device = SDL_OpenAudioDevice(nullptr, 0, &want, &got, 0);
        if (device)
            SDL_PauseAudioDevice(device, 0);
        return device != 0;
    }
};
