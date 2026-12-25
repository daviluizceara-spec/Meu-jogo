#pragma once
#include <SDL2/SDL.h>
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include "data.h"
struct Sound {
    static constexpr int length = 17280;
    int16_t clips[7][length]{};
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
        // Render the moth once, outside the real-time callback. Filtered air, wing
        // pulses and inharmonic chitin resonances have separate envelopes.
        unsigned seed = 91;
        float air = 0, low = 0;
        for (int i = 0; i < length; i++) {
            float u = float(i) / length, t = i / 48000.f;
            seed = seed * 1664525u + 1013904223u;
            float noise = (seed >> 16) / 32768.f - 1;
            air += .36f * (noise - air);
            low += .044f * (noise - low);
            float wave = air - low, env = sinf(3.14159265f * u);
            float wing = .55f + .45f * cosf(160 * t + 82 * t * t);
            clips[2][i] = int16_t(env * wing * (7200 * sinf(t * (2020 + 2100 * u)) + 4700 * wave));
            clips[3][i] = int16_t(env * (19000 * low + 6300 * wing * sinf(t * (950 + 1800 * u))));
            clips[4][i] = int16_t(env * (15800 * wave + 21800 * low));
            clips[5][i] =
                int16_t((1 - u) * (1 - u) * (10300 * sinf(6225 * t) + 5200 * sinf(9693 * t) + 6800 * wave));
            clips[6][i] = int16_t(env * (6400 * sinf(t * (4530 - 1950 * u)) +
                                         5600 * sinf(t * (7020 - 2100 * u)) + 8900 * wave));
        }
        return true;
    }
    void trigger(int mask, int volume) {
        if (!mask)
            return;
        if (device)
            SDL_LockAudioDevice(device);
        const int pitch[] = {256, 309, 214, 256, 182, 151, 365, 256, 180, 288, 273, 121};
        for (int i = 0; i < 12; ++i)
            if (mask & (1 << i))
                voices[next++ % 8] = {i >= 7 ? i - 5 : int(i == 3 || i == 5), 0, pitch[i],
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
