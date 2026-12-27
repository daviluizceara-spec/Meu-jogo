#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "room.h"
#include "ldtk.h"
#include "controls.h"
#include "sound.h"
struct Game {
    Room room;
    SDL_Window *window = nullptr;
    SDL_Surface *screen = nullptr, *buffer = nullptr;
    ~Game() {
        SDL_FreeSurface(buffer);
        if (window)
            SDL_DestroyWindow(window);
    }
    void rect(SDL_Rect box, Uint8 c) { SDL_FillRect(buffer, &box, SDL_MapRGB(buffer->format, c, c, c)); }
    void fps(int value) {
        // 3 by 5 bitmap digits followed by FPS.
        const unsigned glyph[] = {31599, 11415, 29671, 29647, 23497, 31183, 31215,
                                  29257, 31727, 31695, 31204, 31716, 31183};
        int digits[] = {value / 100 % 10, value / 10 % 10, value % 10, 10, 11, 12};
        rect({48, 208, 120, 36}, 16);
        for (int i = 0; i < 6; i++)
            for (int j = 0; j < 15; j++)
                if ((i || digits[i]) && (glyph[digits[i]] & (1u << (14 - j))))
                    rect({56 + 16 * i + 4 * (j % 3) + (i > 2 ? 10 : 0), 216 + 4 * (j / 3), 4, 4}, 245);
    }
    bool play() {
#ifdef PS4
        if (!room.init("/app0/assets/motion.bin"))
            return false;
#else
        if (!room.init("assets/motion.bin"))
            return false;
#endif
        int viewWidth = width, viewHeight = height;
#ifdef _WIN32
        SDL_Rect desktop{};
        if (!SDL_GetDisplayUsableBounds(0, &desktop)) {
            int unit = int(fminf((desktop.w - 16) / 16.f, (desktop.h - 52) / 9.f));
            if (unit > 0 && unit < 120) {
                viewWidth = 16 * unit;
                viewHeight = 9 * unit;
            }
        }
#endif
        window = SDL_CreateWindow("Travessia", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, viewWidth,
                                  viewHeight, 0);
        if (!window)
            return false;
        screen = SDL_GetWindowSurface(window);
        buffer = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
        if (!screen || !buffer || buffer->pitch != width * 4)
            return false;
        SDL_SetSurfaceBlendMode(buffer, SDL_BLENDMODE_NONE);
#if defined(_WIN32)
        char path[2048];
        char *baseDir = SDL_GetBasePath();
        snprintf(path, sizeof path, "%sRuinas-do-Silencio.ldtk", baseDir ? baseDir : "");
        SDL_free(baseDir);
#elif defined(PS4)
        const char *path = nullptr;
#else
        const char *path = "ldtk/Ruinas-do-Silencio.ldtk";
#endif
        if (!Ruins::world().load(path)) {
#ifndef PS4
            SDL_ShowSimpleMessageBox(
                SDL_MESSAGEBOX_ERROR, "Travessia",
                "Mapa LDtk invalido. Verifique Collision, Pontos e as chegadas ou remova a copia externa.",
                window);
#endif
            return false;
        }
        if (!room.spring.prepare(Ruins::level(Ruins::Spring)))
            return false;
        Controls controls;
        Motion m;
        Combat combat;
        Journey journey;
#ifdef PS4
        journey.begin(combat, m, "TRAVESSIA");
#else
        char *folder = SDL_GetPrefPath("Travessia", "Greybox");
        journey.begin(combat, m, folder);
        SDL_free(folder);
#endif
        Sound sound;
        if (!sound.start())
            fprintf(stderr, "Audio: %s\n", SDL_GetError());
        bool show = false, done = false;
        auto freq = SDL_GetPerformanceFrequency();
        if (!freq)
            return false;
        Uint64 start = SDL_GetPerformanceCounter(), mark = start, next = 0;
        int rate = 0, frames = 0;
        while (!done) {
            auto now = SDL_GetPerformanceCounter();
            auto tick = (now - start) * 60 / freq;
            if (tick < next) {
                SDL_Delay(1);
                continue;
            }
            unsigned steps = tick - next >= 5 ? 12 : 2 * unsigned(tick - next + 1);
            next = tick + 1;
            auto input = controls.poll(show, done, &combat.lab);
            if (controls.reset || controls.swap) {
                if (controls.swap)
                    journey.training(combat, m);
                else
                    journey.retry(combat, m);
                controls.request = Cut::None;
                input = {};
            }
            while (steps--) {
                journey.step(combat, m, input, controls.request, controls.use);
                controls.use = false;
                controls.request = Cut::None;
                input.tap = input.dash = input.hurt = false;
            }
            sound.environment(m.site, combat.lab.volume);
            sound.trigger(combat.sounds, combat.lab.volume);
            combat.sounds = 0;
            room.explore((unsigned *)buffer->pixels, m, combat, journey);
            if (now - mark >= freq) {
                rate = int(frames * double(freq) / (now - mark) + .5);
                frames = 0;
                mark = now;
            }
            if (show)
                fps(rate);
            int blit = screen->w == width && screen->h == height
                           ? SDL_BlitSurface(buffer, nullptr, screen, nullptr)
                           : SDL_BlitScaled(buffer, nullptr, screen, nullptr);
            if (blit || SDL_UpdateWindowSurface(window))
                return false;
            ++frames;
        }
        return true;
    }
};
int main(int, char **) {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO))
        return 1;
    bool ok;
    {
        Game game;
        ok = game.play();
        if (!ok)
            fprintf(stderr, "Falha de video ou assets/motion.bin: %s\n", SDL_GetError());
    }
    SDL_Quit();
    return ok ? 0 : 1;
}
