#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../room.h"
#include <cassert>
#include <initializer_list>

static unsigned pixels[width * height];
static int silhouette(Actor &actor, float zoom) {
    memset(pixels, 0, sizeof pixels);
    actor.draw(pixels, Motion{}, {}, zoom);
    int low = height, high = 0;
    for (int i = 0; i < width * height; ++i) {
        if (!pixels[i])
            continue;
        int row = i / width;
        if (row < low)
            low = row;
        high = row;
    }
    return high - low + 1;
}

static void hudTest(Room &scene) {
    Combat c;
    Motion m;
    c.lab.capacity = Vitality::slots;
    c.restart(m, true);
    c.life.hp = 5;
    c.life.energy = 3;
    c.life.shownHP = 5;
    c.life.shownEnergy = 3;
    scene.draw(pixels, m, &c);
    auto src =
        SDL_CreateRGBSurfaceWithFormatFrom(pixels, width, height, 32, width * 4, SDL_PIXELFORMAT_ARGB8888);
    assert(src);
    SDL_SetSurfaceBlendMode(src, SDL_BLENDMODE_NONE);
    for (int h : {540, 720, 1080}) {
        int w = h * 16 / 9;
        auto dst = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
        assert(dst && !SDL_BlitScaled(src, nullptr, dst, nullptr));
        auto count = [&](int x0, int y0, int x1, int y1, bool red) {
            int total = 0;
            for (int y = y0 * h / height; y < y1 * h / height; y++) {
                auto row = (unsigned *)((char *)dst->pixels + y * dst->pitch);
                for (int x = x0 * w / width; x < x1 * w / width; x++) {
                    unsigned col = row[x];
                    int r = (col >> 16) & 255, g = (col >> 8) & 255, b = col & 255;
                    total += red ? (r > 180 && r - g > 85 && b < 130) : (g > 180 && b > 150 && g - r > 36);
                }
            }
            return total;
        };
        for (int i = 0; i < 8; ++i) {
            int x = 150 + 52 * i;
            assert((count(x + 20, 49, x + 56, 92, true) > 30) == (i < 5));
        }
        for (int i = 0; i < 6; ++i) {
            int x = 165 + 81 * (i / 2) + (i % 2 ? 48 : 14);
            assert((count(x, 127, x + 24, 146, false) > 10) == (i < 3));
        }
        SDL_FreeSurface(dst);
    }
    SDL_FreeSurface(src);
    puts("HUD: distinct full/empty feathers and half charges at 960x540, 1280x720, 1920x1080 using "
         "SDL_BlitScaled OK");
}
int main() {
    Room scene;
    assert(scene.init("assets/motion.bin"));
    hudTest(scene);
    int before = silhouette(scene.actor, 1);
    int after = silhouette(scene.actor, Room::zoom);
    float ratio = float(after) / before;
    assert(before > 250 && ratio >= .6f && ratio <= .7f);
    printf("Idle silhouette at 1080p: %d -> %d px, %.2f%% smaller\n", before, after, 100 * (1 - ratio));
    Combat c;
    c.lab.boxes = c.lab.open = true;
    c.lab.shake = 12;
    Motion m;
    for (int face : {-1, 1}) {
        m.face = face;
        m.x = face > 0 ? room - Motion::half : Motion::half;
        m.cam = face > 0 ? room - width + 148 : -148;
        for (int i = 0; i < 38; ++i) {
            m.camY = i % 2 ? -460 : 0;
            c.action = {Cut::Across, face, i, false};
            c.blade = weapon(m, c.action);
            c.shakeLife = 15 - i % 15;
            scene.draw(pixels, m, &c);
        }
    }
    puts("76 extreme camera frames, max shake, collision overlay and lab OK");
}
