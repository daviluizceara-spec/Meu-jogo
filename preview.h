#pragma once
#include <SDL2/SDL.h>

// Average in premultiplied alpha so clear texels cannot tint the outline.
// The resulting surface uses straight alpha for SDL_BLENDMODE_BLEND.
inline SDL_Surface* halfSize(const Uint8* pixels, int w, int h) {
    SDL_Surface* out = SDL_CreateRGBSurfaceWithFormat(0, w/2, h/2, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!out) return nullptr;
    for (int y = 0; y < out->h; ++y) {
        auto row = reinterpret_cast<Uint32*>(static_cast<Uint8*>(out->pixels) + y*out->pitch);
        for (int x = 0; x < out->w; ++x) {
            unsigned a = 0, r = 0, g = 0, b = 0;
            for (int j = 0; j < 2; ++j) {
                for (int i = 0; i < 2; ++i) {
                    auto p = pixels + 4*((2*y+j)*w + 2*x+i);
                    a += p[3];
                    r += p[0]*p[3];
                    g += p[1]*p[3];
                    b += p[2]*p[3];
                }
            }
            row[x] = a ? SDL_MapRGBA(out->format, (r+a/2)/a, (g+a/2)/a, (b+a/2)/a, (a+2)/4) : 0;
        }
    }
    return out;
}
