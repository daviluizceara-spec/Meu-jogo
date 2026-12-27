#pragma once
#include "ink.h"

struct Hud {
    Piece art[6];
    bool load() {
#ifdef PS4
        Data f("/app0/assets/hud.bin");
#else
        Data f("assets/hud.bin");
#endif
        for (auto &p : art)
            if (!p.read(f))
                return false;
        return true;
    }

    // Use the same premultiplied pieces as the actor, in screen coordinates.
    void draw(Ink ink, const Vitality &v, bool compact = false) {
        if (compact) ink.zoom = .76f;
        auto stamp = [&](int i, int x, int y, int opacity = 256, int light = 0, int flip = 1) {
            Piece &p = art[i];
            p.zoom = ink.zoom;
            p.opacity = opacity;
            p.light = light;
            p.paint(ink.buf, Joint(0, {0, 0}, {float(x * flip), float(y)}), flip);
        };
        int end = 176 + 52 * v.maximum;
        ink.line(147, 106, end, 106, 0x170f20, 256, 7);
        ink.line(147, 103, end, 103, 0x835646, 256, 1);
        ink.line(147, 106, end, 106, 0xffce88);
        stamp(5, end - 13, 71);
        for (int i = 0; i < v.maximum; i++) {
            int x = 150 + i * 52;
            float a = Motion::ease(v.shownHP - i);
            float hurt = i == v.hp && v.wound ? v.wound / 46.f : 0;
            float heal = i == v.hp - 1 && v.bloom ? v.bloom / 54.f : 0;
            int y = 33 + int(6 * sinf(pi * hurt) - 10 * sinf(pi * heal));
            stamp(1, x, y);
            if (a > 0)
                stamp(2, x, y, int(256 * a), int(208 * hurt + 117 * heal));
            if (hurt > 0 || heal > 0) {
                float t = 1 - hurt - heal;
                for (int j = 0; j < 6; j++) {
                    int X = x + 36 + int((13 + t * 27) * cosf(j * 2.4f));
                    int Y = y + 36 + int((12 + t * 25) * sinf(j * 2.4f) + (hurt ? 1 : -1) * t * 26);
                    ink.diamond(X, Y, 3, 7, hurt ? 0xff9372 : 0xfffabe, int(232 * sinf(pi * t)));
                }
            }
        }
        for (int i = 0; i < Vitality::capacity / 2; i++) {
            int x = 165 + i * 81;
            stamp(3, x, 114);
            for (int j = 0; j < 2; j++) {
                int n = i * 2 + j;
                float a = Motion::ease(v.shownEnergy - n);
                int flare = v.channel && n >= v.energy - Vitality::cost && n < v.energy
                                ? int(115 - 107 * cosf(v.channel * .18f))
                                : 0;
                if (a > 0)
                    stamp(4, x + 86 * j, 114, int(256 * a), flare, j ? -1 : 1);
            }
        }
        stamp(0, 32, 24, 256, int(v.channel * .9f + v.bloom * 2));
        if (v.channel) {
            float t = v.channel / float(v.healTicks());
            for (int j = 0; j < 70 * t; j++) {
                float a = pi * .5f + 2 * pi * j / 70;
                ink.disc(107 + int(52 * cosf(a)), 106 + int(52 * sinf(a)), 2, 0xaaffee, 216);
            }
        }
        ink.zoom = 1;
        if (!v.alive() && v.fallen > 24) {
            int alpha = int(215 * Motion::ease((v.fallen - 24) / 50.f));
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x) {
                    unsigned &p = ink.buf[y * width + x];
                    p = blend2(p, 0xff130d20, alpha);
                }
            if (v.fallen > 62) {
                ink.text(862, 425, "SEM VIDA", 0xffddab, 4);
                ink.line(790, 483, 1130, 483, 0xba8357);
                ink.diamond(960, 483, 9, 14, 0xffe9bc);
#ifdef PS4
                ink.text(834, 516, "L3 - REINICIAR", 0x99f2eb);
#else
                ink.text(843, 516, "R - REINICIAR", 0x99f2eb);
#endif
            }
        }
    }
    // Two spirals of petals converge at the brooch, then lift as the mask rises.
    static void petals(Ink &ink, const Motion &m, const Vitality &v) {
        if (!v.channel && !v.bloom)
            return;
        float t = v.channel ? v.channel / float(v.healTicks()) : 1 - v.bloom / 54.f;
        int x = int(m.x) - ink.cx, y = int(m.y) - ink.cy;
        float a = v.channel ? Motion::ease(t * 4) : 1 - Motion::ease(t);
        float light = a * (v.channel ? t : 1);
        int center = y - 144;
        for (int i = 6; i > 0; i--)
            ink.disc(x, center, 24 * i, 0x42ebce, int(light * 17));
        if (v.bloom) {
            float r = Motion::ease(t);
            ink.disc(x, center, int(52 + 172 * r), 0x91fff0, int(a * 209), 3);
            ink.diamond(x, center, 12, int(200 * a), 0xe7ffff, int(201 * a));
            ink.diamond(x, center, int(152 * a), 6, 0xffefbf, int(234 * a));
        }
        for (int j = 0; j < 28; j++) {
            float p = v.channel ? fmodf(t * 1.6f + j * .137f, 1.f) : t;
            float angle = j * 2.4f + t * 5;
            float r = v.channel ? (138 - 120 * p) : 36 + 151 * Motion::ease(p);
            int u = x + int(cosf(angle) * r);
            int w = v.channel ? y - 7 - int(p * 142 + 31 * sinf(angle))
                              : center + int(sinf(angle) * r * .8f - 167 * p);
            int opacity = int(251 * a * (v.channel ? sinf(pi * p) : 1));
            ink.diamond(u, w, 3 + j % 3, 6 + j % 7, j % 3 ? 0x78fff0 : 0xffdc94, opacity);
            ink.diamond(u, w, 2, 5, 0xfffcdc, opacity);
        }
        for (int i = 0; i < 78; i++) {
            float phase = pi * 2 * i / 78;
            int u = x + int((126 - 55 * t) * cosf(phase));
            int w = y - 4 + int(15 * sinf(phase));
            ink.diamond(u, w, 4, 2, 0xb2ffe9, int(a * 180));
        }
    }
};
