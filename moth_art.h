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
    // A tapered, two-tone scale turning in flight.
    static void scale(Ink &ink, int x, int y, float angle, float size, int alpha, unsigned tint) {
        if (alpha <= 0 || size < 1)
            return;
        float c = cosf(angle), s = sinf(angle);
        int w = int(size * .32f);
        for (int j = -w; j <= w; j++) {
            float extent = size * (1 - fabsf(float(j)) / (w + 1));
            ink.line(x + int(c * extent - s * j), y + int(s * extent + c * j),
                     x - int(c * extent * .58f + s * j), y - int(s * extent * .58f - c * j),
                     j == 0 ? 0xfff2c7 : tint, alpha);
        }
    }
    static void stream(Ink &ink, const Vespera &v, unsigned tint) {
        if (!v.samples)
            return;
        float fade = v.phase == Vespera::Recover ? 1 - v.progress(10) : 1;
        for (int n = v.samples - 1; n > 0; --n) {
            float q = 1 - n / float(v.samples);
            auto p = v.wake[n], b = v.wake[n - 1];
            float dx = b.x - p.x, dy = b.y - p.y;
            float length = fmaxf(1, hypotf(dx, dy));
            int w = int(2 + 18 * q * fade);
            for (int j = -w; j <= w; ++j) {
                int X = int(-dy * j / length) - ink.cx, Y = int(dx * j / length) - ink.cy;
                int a = int(223 * fade * q * (1 - fabsf(float(j)) / w));
                ink.line(int(p.x) + X, int(p.y) + Y, int(b.x) + X, int(b.y) + Y, abs(j) < 3 ? 0xfffbe0 : tint,
                         a);
            }
            if (n % 2)
                scale(ink, int(p.x) - ink.cx, int(p.y) - ink.cy + 23, atan2f(dy, dx), 8 * q, int(204 * fade),
                      tint);
        }
    }
    void draw(Ink &ink, const Vespera &v, bool debug) {
        if (v.phase == Vespera::Gone)
            return;
        float coil = v.coil(), strike = v.swing(), fall = v.fall(), beat = v.beat;
        float vanish = v.phase == Vespera::Fall ? Motion::ease((v.age - 67) / 61.f) : 0;
        int flash = v.phase == Vespera::Wound || v.phase == Vespera::Fall
                        ? int(131 * (1 - Motion::ease(v.age / 14.f)))
                        : 0;
        int x = int(v.x) - ink.cx, y = int(v.y) - ink.cy;
        int mirror = -v.face;
        unsigned tint = v.backswing() ? 0xff4260 : v.high ? 0x97eeff : 0xffac46;
        float beatShape = sinf(beat) + .19f * sinf(2 * beat + .4f);
        float compact = v.phase == Vespera::Fall ? v.progress(30) * (1 - v.progress(79)) : 0;
        float recoil = v.stagger(), tuck = v.tuck(), brake = sinf(pi * v.release());
        float turn = v.turn ? sinf(pi * v.turn / 20.f) : 0;
        float fan = v.backswing() ? coil : 0;
        float pitch = -.35f * fan + .18f * (1 - cosf(beat)) + .24f * coil + .18f * tuck + .25f * turn;
        auto local = [&](float a, float b) { return v.local(a, b, v.tilt()); };
        auto paint = [&](int index, Point2 pos, float angle, float px, float py, int shade = 256) {
            auto &piece = parts[index];
            piece.zoom = ink.zoom;
            bool wingPart = index == 0 || index == 5;
            piece.span =
                wingPart ? limit(1 - pitch * (index == 0 ? .89f : .58f) - .23f * compact, .49f, 1) : 1;
            piece.dissolve = limit(vanish * (wingPart ? 1.32f : 1.02f), 0, 1);
            piece.opacity = int(256 * (1 - vanish * .46f));
            piece.light = flash;
            Joint joint(angle, {px, py}, {(pos.x - ink.cx) * mirror, pos.y - ink.cy});
            piece.paint<false>(ink.buf, joint, mirror, 0, 320, shade);
        };
        int shadow = int((1 - vanish) * limit((v.y - v.base - 490) * .45f, 0, 100));
        int floor = int(v.base + 902) - ink.cy;
        for (int i = -4; i <= 4; i++)
            if (shadow > abs(i) * 11)
                ink.line(x - shadow + abs(i) * 11, floor + i, x + shadow - abs(i) * 11, floor + i,
                         0x160e21, shadow);
        float flap = beatShape * (.32f - .22f * coil - .16f * strike - .18f * fall);
        float flex = v.reaction == Cut::Up ? -.29f : v.reaction == Cut::Down ? .54f : .31f;
        const float feather = v.brake() * (.21f + .08f * sinf(beat - .6f));
        float wing = flap - 1.02f * fan + .67f * coil - .15f * strike + flex * recoil + .75f * fall +
                     .47f * compact - .19f * tuck - feather;
        float lag = sinf(beat - .84f);
        float drift = .12f * sinf(beat * .5f - .5f) + .08f * lag - .18f * coil - .32f * strike +
                      .15f * brake + .20f * recoil;
        auto wingBase = local(-22, -21);
        paint(0, local(-40, -23), wing - .42f + .17f * lag - .14f * flap, 36, 268, 154);
        paint(5, local(1, -22), .14f + .17f * lag + fall * .57f, 25, 134, 148);
        paint(4, local(67, 8), drift + .4f * fan + .24f + .09f * sinf(beat * .5f), 15, 122, 168);
        paint(4, local(74, 4), drift - .28f * fan - .26f + .14f * sinf(beat * .5f - 1.4f), 15, 122);
        paint(3, local(-53, -5), v.hookAngle() + .38f + .17f * lag, 95, 58, 127);
        paint(5, local(3, 8), .41f + .16f * lag + .22f * coil + .15f * fall - .15f * brake, 32, 135, 202);
        paint(0, wingBase, wing, 36, 268);
        paint(1, {v.x, v.y}, v.tilt(), 150, 154);
        paint(2, v.head(),
              v.tilt() + (v.high ? .18f : -.14f) * coil + .076f * cosf(beat * .53f) + .25f * fall -
                  .16f * brake - .18f * recoil,
              115, 165);
        paint(3, v.hinge(), v.hookAngle(), 95, 58);
        auto lamp = local(83, 4);
        float glow = limit(.16f + .1f * sinf(beat) + coil * .84f, 0, 1) * (1 - vanish);
        for (int i = 5; i > 0; i--)
            ink.disc(int(lamp.x) - ink.cx, int(lamp.y) - ink.cy, i * 15, coil > 0 ? tint : 0xffb141,
                     int(47 * glow));
        if (v.phase == Vespera::Notice || v.phase == Vespera::Coil) {
            auto h = v.head();
            int ex = int(h.x) - ink.cx, ey = int(h.y) - ink.cy + 10;
            float a = v.phase == Vespera::Notice ? sinf(pi * v.age / 44) : coil;
            ink.diamond(ex, ey, 13, int(14 + 32 * a), tint, int(194 * a));
            ink.diamond(ex, ey, int(13 + 63 * a), 4, 0xfff9c9, int(245 * a));
        }
        if (v.phase == Vespera::Coil) {
            if (v.returning) {
                // Two converging crescents also distinguish the reply without color.
                float t = v.progress(v.windup);
                for (int side = -1; side <= 1; side += 2) {
                    float r = 259 - 93 * t;
                    float fade = sinf(pi * t);
                    for (int j = 0; j < 48; ++j) {
                        float a = (j - 24) * .044f + side * (.45f - .72f * t);
                        float b = a + .044f;
                        float bulge = sinf(pi * j / 48);
                        int u = x + int(side * r * cosf(a)), w = y + int(r * sinf(a));
                        int endX = x + int(side * r * cosf(b)), endY = y + int(r * sinf(b));
                        ink.line(u, w, endX, endY, 0xc82a54, int(7 * fade), int(12 * bulge));
                        ink.line(u, w, endX, endY, tint, int(48 * fade), int(5 * bulge));
                        ink.line(u, w, endX, endY, 0xffe4b0, int(195 * bulge * fade));
                        if (j % 12 == 0)
                            scale(ink, u + int(side * 24 * cosf(a)), w + int(24 * sinf(a)),
                                  pi * .5f + side * a, 14 * fade, int(220 * fade), 0xff7580);
                    }
                }
            }
            auto tip = v.edge(2);
            int u = int(tip.x) - ink.cx, w = int(tip.y) - ink.cy;
            for (int i = 0; i < 12; ++i) {
                float t = fmodf(i * .293f + v.age / 48.f, 1.f);
                float a = i * 2.4f + v.time * 1.8f;
                float r = 115 * (1 - t);
                scale(ink, u + int(cosf(a) * r), w + int(sinf(a) * r), a, 11 * sinf(pi * t), int(223 * coil),
                      tint);
            }
            float flare = Motion::ease((v.age - v.windup + 16) / 14.f);
            ink.diamond(u, w, 9, int(47 * flare) + 1, tint, int(244 * flare));
            ink.diamond(u, w, int(64 * flare), 5, 0xfffacc, int(254 * flare));
        }
        stream(ink, v, tint);
        if (v.phase == Vespera::Recover && !v.spent) {
            for (int i = 0; i < 8; i++) {
                float t = limit((v.age - i * 3) / 70.f, 0, 1);
                scale(ink, x + int(128 * cosf(i * 2.4f) - 59 * t * v.face), y + int(40 + 120 * t), 6 * t + i,
                      10, int(200 * sinf(pi * t)), 0xd29b67);
            }
        }
        if (v.phase == Vespera::Fall) {
            float ring = Motion::ease((v.age - 74) / 36.f);
            if (ring > 0 && ring < 1) {
                ink.disc(x, y - 38, int(213 * ring), 0xffb456, int(192 * (1 - ring)), 3);
                ink.diamond(x, y - 38, int(170 * ring), 6, 0xffedb6, int(250 * (1 - ring)));
            }
            for (int j = 0; j < 72; ++j) {
                float t = limit((v.age - 38 - j * .64f) / 76.f, 0, 1);
                float a = 2.4f * j;
                int X = x + int(cosf(a) * (48 + 208 * t) + 33 * sinf(7 * t + a));
                int Y = y + int(sinf(a) * 69 - t * (176 + j % 8 * 34) + 30 * sinf(t * 5 + a));
                scale(ink, X, Y, a + t * 5, 5 + j % 13, int(232 * sinf(pi * t)), j % 3 ? 0xffaa54 : 0xffecc4);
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
