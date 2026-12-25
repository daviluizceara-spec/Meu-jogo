#pragma once
#include "ink.h"

struct MothArt {
    Piece parts[6];
    bool load() {
#ifdef PS4
        Data data("/app0/assets/vespera.bin");
#else
        Data data("assets/vespera.bin");
#endif
        for (auto &p : parts)
            if (!p.read(data))
                return false;
        return true;
    }
    void draw(Ink &ink, const Vespera &v, bool debug) {
        if (v.phase == Vespera::Gone)
            return;
        float coil = v.coil(), strike = v.swing(), fall = v.fall(), beat = v.beat;
        float vanish = v.phase == Vespera::Fall ? Motion::ease((v.age - 54) / 57.f) : 0;
        int flash = v.phase == Vespera::Wound || v.phase == Vespera::Fall
                        ? int(208 * (1 - Motion::ease(v.age / 14.f)))
                        : 0;
        int x = int(v.x) - ink.cx, y = int(v.y) - ink.cy;
        int mirror = -v.face;
        auto local = [&](float a, float b) { return v.local(a, b, v.tilt()); };
        auto paint = [&](int index, Point2 pos, float angle, float px, float py, int shade = 256) {
            auto &piece = parts[index];
            piece.zoom = ink.zoom;
            piece.opacity = int(256 * (1 - vanish));
            piece.light = flash;
            Joint joint(angle, {px, py}, {(pos.x - ink.cx) * mirror, pos.y - ink.cy});
            piece.paint(ink.buf, joint, mirror, 0, 320, shade);
        };
        int shadow = int((1 - vanish) * limit((v.y - 490) * .45f, 0, 100));
        for (int i = -4; i <= 4; i++)
            ink.line(x - shadow + abs(i) * 11, 902 - ink.cy + i, x + shadow - abs(i) * 11, 902 - ink.cy + i,
                     0x160e21, shadow);
        float flap = sinf(beat) * (.33f - .23f * coil);
        float wing = flap + .51f * coil + .23f * strike + .49f * v.stagger() + .98f * fall;
        float drift = .19f * sinf(beat * .5f - .5f) + .23f * coil;
        auto wingBase = local(-22, -21);
        paint(0, local(-40, -23), wing - .51f + .11f * cosf(beat), 36, 268, 148);
        paint(5, local(1, -22), .19f + flap * .61f + fall, 25, 134, 154);
        paint(4, local(67, 8), drift + .24f, 15, 122, 168);
        paint(4, local(74, 4), drift - .26f, 15, 122);
        paint(3, local(-53, -5), v.hookAngle() + .44f, 95, 58, 127);
        paint(5, local(3, 8), .46f + flap * .65f + fall * .39f, 32, 135, 202);
        paint(0, wingBase, wing, 36, 268);
        paint(1, {v.x, v.y}, v.tilt(), 150, 154);
        paint(3, v.hinge(), v.hookAngle(), 95, 58);
        paint(2, v.head(), v.tilt() - .12f * coil + .055f * cosf(beat * .53f) + .34f * fall, 115, 165);
        auto lamp = local(83, 4);
        float glow = limit(.16f + .1f * sinf(beat) + coil * .84f, 0, 1) * (1 - vanish);
        for (int i = 5; i > 0; i--)
            ink.disc(int(lamp.x) - ink.cx, int(lamp.y) - ink.cy, i * 15, 0xffb141, int(47 * glow));
        if (v.phase == Vespera::Notice || v.phase == Vespera::Coil) {
            auto h = v.head();
            int ex = int(h.x) - ink.cx, ey = int(h.y) - ink.cy + 8;
            float a = v.phase == Vespera::Notice ? sinf(pi * v.age / 44) : coil;
            ink.diamond(ex, ey, 13, int(14 + 32 * a), 0xffd881, int(194 * a));
            ink.diamond(ex, ey, int(13 + 90 * a), 6, 0xfff9c9, int(245 * a));
        }
        if (v.phase == Vespera::Dive) {
            int X = x, Y = y;
            for (int i = 0; i < 4; i++) {
                int U = int(mix(v.x, v.startX, .76f)) - ink.cx, V = int(mix(v.y, v.startY, .76f)) - ink.cy;
                ink.line(X, Y + i * 19, U, V - 35 + i * 23, i % 2 ? 0xff9d53 : 0xffedb0, 110, 1);
            }
            auto p = v.edge(2);
            int u = int(p.x) - ink.cx, w = int(p.y) - ink.cy;
            for (int j = 0; j < 6; j++)
                ink.line(u, w + j, u - v.face * (115 - j * 11), w + 43 - j * 6, 0xffbd55, 155, 1);
        }
        if (v.phase == Vespera::Fall) {
            for (int j = 0; j < 58; j++) {
                float u = limit((v.age - j * .62f) / 90, 0, 1);
                float a = 2.4f * j;
                int X = x + int(cosf(a) * (38 + u * 185) + 36 * sinf(5 * u + a)),
                    Y = y + int(sinf(a) * 66 - u * u * (220 + j % 9 * 25));
                ink.diamond(X, Y, 3 + j % 5, 5 + j % 12, j % 3 ? 0xffb568 : 0xfff5c6,
                            int(248 * sinf(pi * u)));
            }
        }
        if (debug && v.alive()) {
            for (int i = 0; i < 3; i++) {
                auto d = v.body(i);
                ink.disc(int(d.center.x) - ink.cx, int(d.center.y) - ink.cy, int(d.radius), 0xfbd06d, 255, 2);
            }
            if (v.dangerous())
                for (int i = 0; i < 2; i++) {
                    auto a = v.edge(i), b = v.edge(i + 1);
                    ink.line(a.x - ink.cx, a.y - ink.cy, b.x - ink.cx, b.y - ink.cy, 0xff335a, 128, 13);
                }
        }
    }
};
