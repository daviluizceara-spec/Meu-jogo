#pragma once
#include <SDL2/SDL.h>
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include "data.h"
#include "region.h"
#include "spring_audio.h"
struct Sound {
    SpringAudio spring;
    unsigned interactiveCue=0;
    static constexpr int length = 17280;
    int16_t clips[21][length]{};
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
            float ripple = .5f + .5f * cosf(102 * t + 4 * sinf(17 * t));
            float rasp = sinf(3960 * t + 1.7f * sinf(320 * t) + u * 17);
            clips[2][i] = int16_t(env * ripple * (4400 * rasp + 10200 * wave + 2400 * sinf(5981 * t)));
            clips[3][i] = int16_t(
                env * (18100 * low + 4400 * wing * sinf(t * (945 + 1800 * u)) + 5100 * wave * ripple));
            clips[4][i] =
                int16_t(env * (15100 * wave + 17200 * low + 4800 * sinf(2090 * t - 750 * u * u) * wing));
            clips[5][i] =
                int16_t((1 - u) * (1 - u) * (9100 * sinf(6225 * t) + 5300 * sinf(9693 * t) + 8800 * wave));
            clips[6][i] = int16_t(
                env * (6100 * sinf(t * (2530 - 930 * u)) + 3200 * sinf(3571 * t) + 11500 * wave * wing));
            // Low chitin thump, flapping membrane and a shower of resonant scales.
            clips[7][i] = int16_t((1 - u) * (1 - u) *
                                  (14400 * sinf(805 * t - 114 * u * u) + 11300 * low + 2700 * rasp));
            clips[8][i] = int16_t(env * ripple * ripple * (19200 * wave + 9000 * low));
            // A rising breath and a glass resonance when the heal actually commits.
            clips[10][i] = int16_t(env * (6100 * wave + 3000 * sinf(t * (1520 + 960 * u))));
            clips[11][i] =
                int16_t(env * (5700 * sinf(4167 * t) + 3100 * sinf(6372 * t) + 2400 * sinf(9103 * t)));
            // Nacar: paired water clicks, a suction chirr, a pressurized jet and cracking glass.
            float click = 0;
            for (int j = 0; j < 3; ++j) {
                float life = u - j * .25f;
                if (life >= 0)
                    click += sinf((1480 + 310 * j) * life + 610 * life * life) * expf(-19 * life);
            }
            clips[12][i] = int16_t(13800 * click);
            clips[13][i] =
                int16_t(env * (5600 * sinf(t * (3150 + 2450 * u) + 3 * sinf(t * 53)) + 10400 * wave * u));
            clips[14][i] = int16_t((1 - u) * (1 - u) * (21800 * wave + 6400 * sinf(t * (3650 - 1510 * u))));
            clips[15][i] = int16_t(6100 * click +
                                   (1 - u) * (6400 * sinf(8342 * t) + 3800 * sinf(6172 * t) + 6900 * wave));
            // Five original non-musical transients: suspended bronze, scraped
            // steel, slab impact, splitting shell and falling masonry.
            float decay = expf(-3.7f * u), scrape = sinf(3720 * t + 3 * sinf(178 * t) + t * 2100 * u);
            clips[16][i] = int16_t(decay * (8400 * sinf(1280 * t) + 6300 * sinf(2192 * t) +
                                            3900 * sinf(3441 * t) + 6200 * wave));
            clips[17][i] = int16_t(env * (12800 * wave + 2900 * scrape + 6800 * low));
            clips[18][i] = int16_t(decay * (13700 * sinf(t * (770 - 355 * u)) + 13200 * wave + 14800 * low));
            clips[19][i] =
                int16_t(env * (19700 * low + 10200 * wave + 4900 * sinf(1990 * t + 1.7f * sinf(83 * t))));
            clips[20][i] =
                int16_t(env * (24000 * low + 12400 * wave * wing + 4500 * sinf(890 * t - 220 * t * u)));
            float shards = 0;
            for (int j = 0; j < 6; j++) {
                float life = u - j * .117f;
                if (life >= 0)
                    shards += sinf((2351 + 997 * j + 83 * j * j) * life) * expf(-life * 9);
            }
            clips[9][i] = int16_t((1 - u) * (7200 * shards + 8700 * wave));
        }
        return spring.load();
    }
    // Update listener and animation edges together, between SDL audio callbacks.
    void interfaceCue(bool confirm,bool title) {
        if(!device)return;
        SDL_LockAudioDevice(device);
        if(title)spring.desired=1;
        spring.play(confirm?SpringAudio::Pickup:SpringAudio::Wood,confirm?.14f:.11f,
                    spring.x,spring.y,confirm?128:54,confirm?.64f:.50f);
        SDL_UnlockAudioDevice(device);
    }
    void update(const Motion &m, const Combat &c, const Journey &j) {
        if (device)
            SDL_LockAudioDevice(device);
        spring.update(m, c, j);
        const auto &event=j.interactives.event;
        if(!event.valid)interactiveCue=0;
        if(event.valid&&interactiveCue!=event.sequence){
            interactiveCue=event.sequence;
            const auto &f=Interactive::profiles[event.type];
            auto clip=f.plant?SpringAudio::Flying:event.type==0?SpringAudio::Hit:
                      event.type==1||event.type==Interactive::gardenWall?SpringAudio::Wood:SpringAudio::Stone;
            spring.play(clip,event.breaking?.45f:.16f,event.x,event.y,event.breaking?360:104,.66f);
        }
        bool local = spring.active;
        if (local)
            airTarget = waterTarget = 0;
        if (device)
            SDL_UnlockAudioDevice(device);
        if (!local) {
            environment(m.site, c.lab.volume);
            trigger(c.sounds, c.lab.volume);
        }
    }
    void trigger(int mask, int volume) {
        if (!mask)
            return;
        if (device)
            SDL_LockAudioDevice(device);
        // Each bit has an independent clip, pitch (8.8 fixed point) and gain.
        struct Cue {
            int sample, pitch, gain;
        };
        static const Cue map[] = {{0, 256, 94},  {0, 309, 94},  {0, 214, 94},  {1, 256, 80},  {0, 182, 62},
                                  {1, 151, 62},  {0, 365, 62},  {2, 246, 68},  {3, 182, 65},  {4, 294, 77},
                                  {5, 273, 67},  {6, 121, 79},  {5, 351, 74},  {7, 224, 72},  {8, 238, 49},
                                  {9, 119, 72},  {3, 292, 78},  {2, 328, 89},  {10, 200, 68}, {11, 190, 83},
                                  {7, 106, 99},  {12, 236, 75}, {13, 244, 68}, {14, 347, 81}, {15, 350, 66},
                                  {15, 126, 83}, {16, 83, 81},  {17, 143, 70}, {18, 185, 83}, {19, 98, 82},
                                  {20, 75, 93}};
        for (unsigned i = 0; i < sizeof(map) / sizeof(map[0]); ++i)
            if (mask & (1 << i)) {
                const auto &cue = map[i];
                voices[next++ % 8] = {cue.sample, 0, cue.pitch, volume * cue.gain};
            }
        if (device)
            SDL_UnlockAudioDevice(device);
    }
    // Low-passed air, stone reverberation and fast spray share one noise stream.
    unsigned breeze = 491;
    float mist = 0, rumble = 0, slow = 0, wind = 0, water = 0, airTarget = 0, waterTarget = 0;
    void environment(int site, int volume) {
        float amount = site < 0 ? 0 : volume * .01f;
        float air = amount * (site == Ruins::Steps || site == Ruins::Bridge ? 1.55f : .82f);
        float spray = amount * (site == Ruins::Canal ? 1.f : site == Ruins::Spring ? .52f : 0.f);
        if (airTarget == air && waterTarget == spray)
            return;
        if (device)
            SDL_LockAudioDevice(device);
        airTarget = air;
        waterTarget = spray;
        if (device)
            SDL_UnlockAudioDevice(device);
    }
    // Soft knee for coincident effects. Below -2 dB the signal is untouched.
    static int16_t protect(float v) {
        float over = fabsf(v) - 26000.f;
        if (over <= 0)
            return int16_t(v);
        return int16_t(copysignf(26000.f + 6600.f * over / (6600.f + over), v));
    }
    void *film = nullptr;
    void (*readFilm)(void *,int16_t *,int) = nullptr;
    float regionGain = 1;
    float general=1,music=1,effects=1;
    void volumes(int all,int score,int sfx){
        if(device)SDL_LockAudioDevice(device);
        general=all*.01f;music=score*.01f;effects=sfx*.01f;
        if(device)SDL_UnlockAudioDevice(device);
    }
    void mixFrames(int16_t *out, int count) {
        if (film) {
            readFilm(film,out,count);
            if(general!=1)for(int i=0;i<count*2;i++)out[i]=int16_t(out[i]*general);
            return;
        }
        for (int i = 0; i < count; i++) {
            regionGain = fminf(1,regionGain+1.f/57600);
            int value = 0;
            if (airTarget || wind > .001f || water > .001f) {
                breeze = breeze * 1664525u + 1013904223u;
                float noise = float(breeze >> 16) / 32768 - 1;
                wind += .00015f * (airTarget - wind);
                water += .00009f * (waterTarget - water);
                mist += .15f * (noise - mist);
                rumble += .011f * (noise - rumble);
                slow += .0012f * (rumble - slow);
                value = int(wind * (rumble - slow) * 5400 + water * (mist - rumble) * 3100);
            }
            for (auto &v : voices)
                if (v.gain) {
                    value += clips[v.sound][v.offset >> 8] * v.gain / 10000;
                    v.offset += v.pitch;
                    if (v.offset >= length * 256)
                        v.gain = 0;
                }
            float l = 0, r = 0;
            spring.mix(l, r,music,effects);
            value=int(value*effects);
            if (l == 0 && r == 0 && regionGain == 1 && general==1)
                out[i * 2] = out[i * 2 + 1] = int16_t(value > 32767    ? 32767
                                                      : value < -32768 ? -32768
                                                                       : value);
            else {
                out[2 * i] = protect((value + l)*regionGain*general);
                out[2 * i + 1] = protect((value + r)*regionGain*general);
            }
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
        // SDL test sinks sleep for an integer number of milliseconds per block.
        const char *driver = SDL_GetCurrentAudioDriver();
        want.samples = driver && (!strcmp(driver,"disk") || !strcmp(driver,"dummy")) ? 960 : 512;
        want.callback = render;
        want.userdata = this;
        device = SDL_OpenAudioDevice(nullptr, 0, &want, &got, 0);
        if (device)
            SDL_PauseAudioDevice(device, 0);
        return device != 0;
    }
};
