#pragma once
#include "actor.h"
#include "ink.h"
#include <string.h>
struct Room {
    static constexpr int bw = 2784, bh = 1440;
    unsigned *sky = nullptr;
    Actor actor;
    ~Room() { free(sky); }
    bool init(const char *path) {
        if (!actor.load(path))
            return false;
        sky = (unsigned *)malloc(bw * bh * 4);
        if (!sky)
            return false;
        // A static colonnade in the distance, sampled with parallax.
        unsigned seed = 497;
        for (int y = 0; y < bh; y++)
            for (int x = 0; x < bw; x++) {
                float h = limit(y / 1020.f, 0, 1);
                float u = fabsf(float((x + 70) % 620 - 310));
                float v = limit(584 - y, 0, 700);
                float d = sqrtf((u + 103) * (u + 103) + v * v);
                float fog = limit(1.2f - h, 0, 1);
                float light = limit((359 - d) / 260, 0, 1);
                float arc = limit((d - 363) * .48f, 0, 1);
                float seam = (fabsf(d - 372) < 1 || fabsf(d - 378) < 1) ? 12 : 0;
                float far = fabsf(float((x + 103) % 124 - 62));
                float sill = limit((y - 870) / 220.f, 0, 1);
                float val = 61 + 110 * h + light * 30 - arc * fog * 43 + seam * fog - sill * 60;
                if (far < 10 && y > 725 + fabsf(far) * 3)
                    val -= 11 * (1 - sill);
                seed = 1664525 * seed + 1013904223;
                int tone = int(val) + int(seed >> 29) - 4;
                sky[y * bw + x] = 0xff000000 | ((tone - 12) << 16) | ((tone + 10) << 8) | (tone + 22);
            }
        return true;
    }
    static constexpr float zoom = 2.f / 3;
    static int screen(int v) { return int(floorf(v * zoom + .5f)); }
    static void box(unsigned *dst, int x, int y, int w, int h, unsigned col) {
        w = screen(x + w) - screen(x);
        h = screen(y + h) - screen(y);
        x = screen(x);
        y = screen(y);
        int x1 = x + w < width ? x + w : width, y1 = y + h < height ? y + h : height;
        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;
        for (int j = y; j < y1; j++)
            for (int i = x; i < x1; i++)
                dst[j * width + i] = col | 0xff000000;
    }
    void draw(unsigned *dst, const Motion &source, const Combat *fight = nullptr) {
        Motion m = source;
        // Widen the view while retaining the original damped follow and room boundaries.
        m.cam = -148 + (m.cam + 148) * (room + 296 - width / zoom) / (room + 296 - width);
        m.camY = m.camY * .78f - 315;
        if (fight && fight->shakeLife) {
            float t = fight->shakeLife;
            float amount = fight->lab.shake * t / (15 * zoom);
            m.cam += amount * sinf(1.67f * t);
            m.camY += amount * .63f * cosf(1.2f * t);
        }
        int off = 48 + int(m.cam * .25f + .5f), row = int(246 + (m.camY + 315) * .45f);
        for (int i = 0; i < height; i++)
            memcpy(dst + i * width, sky + bw * (row + i) + off, width * 4);
        int cx = int(floorf(m.cam + .5f)), cy = int(floorf(m.camY + .5f));
        for (auto b : blocks) {
            int x = b.x - cx, y = b.y - cy;
            if (x + b.w <= 0 || x >= width / zoom || y >= height / zoom)
                continue;
            if (b.x < 0 || b.x >= room) {
                box(dst, x, 0, b.w, height / zoom, 0x1e2a38);
                continue;
            }
            box(dst, x, y, b.w, b.h, 0x18212e);
            box(dst, x, y, b.w, 6, 0xc6b590);
            box(dst, x, y + 6, b.w, 11, 0x435160);
            box(dst, x, y + 20, b.w, 2, 0x927e60);
            for (int k = 0; k < b.w; k += 102) {
                int span = (b.w - k < 102 ? b.w - k : 102);
                box(dst, x + k, y + 3, 2, 14, 0x303545);
                box(dst, x + k + 2, y + 26, span - 3, 17, 0x263143);
                if (b.h > 55) {
                    box(dst, x + k + 4, y + 48, span - 8, b.h - 48, 0x202938);
                    box(dst, x + k + 6, y + 48, span - 12, b.h - 48, 0x151e2b);
                }
            }
            if (b.ledge)
                box(dst, x + 10, y + b.h, b.w - 20, 4, 0x384759);
            if (m.grounded && m.y == b.y && m.overlap(b)) {
                for (int j = 0; j < 5; ++j) {
                    int radius = 65 - j * 6;
                    int start = int(m.x) - cx - radius, end = start + radius * 2;
                    if (start < x)
                        start = x;
                    if (end > x + b.w)
                        end = x + b.w;
                    box(dst, start, y + j, end - start, 1, 0x635950);
                }
            }
        }
        // Dust remains in world space while the camera follows the character.
        for (const auto &p : m.dust)
            if (p.life > 0) {
                float life = p.life / p.duration;
                float radius = zoom * p.radius * (.4f + .6f * life);
                int alpha = int(200 * life);
                unsigned color = p.radius > 4 ? 0xfff4ddb5 : 0xffece8d9;
                int u = screen(int(p.x) - cx), v = screen(int(p.y) - cy);
                for (int j = -int(radius); j <= int(radius); j++) {
                    int r = int((radius - abs(j)) * 1.45f);
                    int Y = v + j;
                    if (Y < 0 || Y >= height)
                        continue;
                    for (int i = -r; i <= r; ++i) {
                        int X = u + i - j * (p.vx > 0 ? 1 : -1);
                        if (X >= 0 && X < width) {
                            auto &pixel = dst[Y * width + X];
                            pixel = blend2(pixel, color, alpha);
                        }
                    }
                }
            }
        if (!fight) {
            actor.draw(dst, m, {}, zoom);
            return;
        }
        Ink ink{dst, cx, cy, zoom};
        for (auto &t : fight->targets)
            ink.gong(t);
        if (fight->action.kind != Cut::None)
            m.face = fight->action.direction;
        ink.spectral(m);
        ink.trail(m, fight->action);
        actor.draw(dst, m, fight->action, zoom);
        ink.recoil(m);
        ink.effects(*fight);
        ink.debug(m, *fight);
        ink.zoom = 1;
        ink.panel(fight->lab);
    }
};
