#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdio.h>
#include "cycle.h"
#include "preview.h"


#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_SIMD
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_FAILURE_STRINGS
#define STBI_MAX_DIMENSIONS 4096
#include "third_party/stb_image.h"

#ifdef PS4
constexpr char root[] = "/app0/assets/idle";
#else
constexpr char root[] = "assets/idle";
#endif

struct Idle {
    SDL_Surface* images[frames] = {};
    SDL_Window* window = nullptr;

    ~Idle() {
        for (auto image : images) SDL_FreeSurface(image);
        if (window) SDL_DestroyWindow(window);
    }

    bool load() {
        for (unsigned i = 0; i < frames; ++i) {
            char path[128];
            snprintf(path, sizeof(path), "%s/idle_%02u.png", root, i);
            int w, h, channels;
            auto pixels = stbi_load(path, &w, &h, &channels, 4);
            if (!pixels) {
                SDL_SetError("PNG ausente ou invalido: %s", path);
                return false;
            }
            if (channels != 4 || w < 2 || h < 2 || w > 3840 || h > 2160 || w%2 || h%2 ||
                (i && (w/2 != images[0]->w || h/2 != images[0]->h))) {
                stbi_image_free(pixels);
                SDL_SetError("Use RGBA com dimensoes pares uniformes ate 3840x2160: %s", path);
                return false;
            }
            images[i] = halfSize(pixels, w, h);
            stbi_image_free(pixels);
            if (!images[i] || SDL_SetSurfaceBlendMode(images[i], SDL_BLENDMODE_BLEND) < 0)
                return false;
        }
        return true;
    }

    bool run() {
        if (!load()) return false;
        window = SDL_CreateWindow("Idle", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  1920, 1080, 0);
        if (!window) return false;
        auto screen = SDL_GetWindowSurface(window);
        if (!screen) return false;
        const auto background = SDL_MapRGB(screen->format, 95, 105, 117);
        const auto frequency = SDL_GetPerformanceFrequency();
        if (!frequency) {
            SDL_SetError("Relogio indisponivel");
            return false;
        }
        const auto start = SDL_GetPerformanceCounter();
        Uint64 next = 0;
        for (;;) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT ||
                    (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
                    return true;
            }
#ifdef CAPTURE_PREVIEW
            const auto tick = next;
#else
            const auto tick = (SDL_GetPerformanceCounter() - start) * displaysPerSecond / frequency;
#endif
            if (tick < next) {
                SDL_Delay(1);
                continue;
            }
            next = tick + 1;
            auto image = images[frameAt(tick)];
            SDL_Rect dest = {(screen->w-image->w)/2, (screen->h-image->h)/2, image->w, image->h};
            if (SDL_FillRect(screen, nullptr, background) < 0 ||
                SDL_BlitSurface(image, nullptr, screen, &dest) < 0 ||
                SDL_UpdateWindowSurface(window) < 0) return false;
#ifdef CAPTURE_PREVIEW
            char path[128];
            snprintf(path,sizeof(path),"capture/frame_%03u.bmp",unsigned(tick));
            if (SDL_SaveBMP(screen,path)!=0) return false;
            if (next==frames) return true;
#endif
        }
    }
};

int main(int, char**) {
    SDL_SetMainReady();
    int result = 1;
    if (SDL_Init(SDL_INIT_VIDEO) == 0) {
        Idle idle;
        if (idle.run()) result = 0;
        else fprintf(stderr, "%s\n", SDL_GetError());
    } else fprintf(stderr, "%s\n", SDL_GetError());
    SDL_Quit();
    return result;
}
