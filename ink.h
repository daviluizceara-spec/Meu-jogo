#pragma once
#include "actor.h"
struct Ink {
    unsigned *buf;
    int cx, cy;
    float zoom = 1;
    void pixel(int x, int y, unsigned col, int alpha = 256) {
        screenPixel(project(x), project(y), col, alpha);
    }
    int project(int v) const { return int(floorf(v * zoom + .5f)); }
    void screenPixel(int x, int y, unsigned col, int alpha) {
        if (unsigned(x) >= width || unsigned(y) >= height || alpha <= 0)
            return;
        auto &dest = buf[y * width + x];
        dest = blend2(dest, col | 0xff000000, alpha);
    }
    void disc(int x, int y, int r, unsigned col, int opacity = 256, int rim = 0) {
        if (x + r < 0 || x - r >= width / zoom || y + r < 0 || y - r >= height / zoom)
            return;
        x = project(x);
        y = project(y);
        r = project(r);
        rim = project(rim);
        for (int j = -r; j <= r; ++j) {
            int span = int(sqrtf(float(r * r - j * j)));
            int hole = (rim && abs(j) < r - rim) ? int(sqrtf(float((r - rim) * (r - rim) - j * j))) : -1;
            for (int i = -span; i <= span; i++)
                if (abs(i) > hole)
                    screenPixel(x + i, y + j, col, opacity);
        }
    }
    void line(int x, int y, int u, int v, unsigned col, int alpha = 256, int thick = 0) {
        int count = 1 + abs(u - x) + abs(v - y);
        for (int k = 0; k <= count; k++) {
            int i = x + (u - x) * k / count, j = y + (v - y) * k / count;
            if (thick)
                disc(i, j, thick, col, alpha);
            else
                pixel(i, j, col, alpha);
        }
    }
    void diamond(int x, int y, int w, int h, unsigned c, int a = 256) {
        x = project(x);
        y = project(y);
        w = project(w);
        h = project(h);
        if (!h)
            return;
        for (int j = -h; j <= h; ++j) {
            int r = w * (h - abs(j)) / h;
            for (int i = -r; i <= r; i++)
                screenPixel(x + i, y + j, c, a);
        }
    }
    void gong(const Target &t) {
        int x = int(t.x) - cx, y = int(t.y) - cy;
        if (x < -90 || x > width / zoom + 90)
            return;
        for (int a = -1; a <= 1; a += 2) {
            line(x + a * 21, -10, x + a * 21, y - 37, 0x252d3a, 256, 1);
            line(x + a * 20, 0, x + a * 20, y - 38, 0xb69a69);
            diamond(x + a * 21, y - 71, 5, 12, 0x283040);
            diamond(x + a * 21, y - 71, 2, 7, 0xe1c091);
        }
        disc(x, y, 49, 0x151d29);
        disc(x, y, 46, 0xc59c6a);
        disc(x, y + 2, 44, 0x61473c);
        disc(x, y, 40, 0x202535);
        disc(x, y, 35, 0xe1bd86, 215, 1);
        for (int i = 0; i < 12; i++) {
            float a = i * pi / 6;
            disc(x + int(43 * cosf(a)), y + int(43 * sinf(a)), 2, 0xfce3aa);
        }
        diamond(x, y, 18, 32, 0xe3bf85);
        diamond(x, y, 15, 26, 0x313949);
        diamond(x, y, 30, 10, 0xe3bf85);
        disc(x, y, 14, 0x161f2a);
        diamond(x, y, 7, 12, 0x98ebe5);
        diamond(x, y, 3, 7, 0xf6ffff);
        if (t.flash) {
            disc(x, y, 46, 0xffffdd, 7 * t.flash);
            disc(x, y, 48 + (24 - t.flash) * 2, 0xffedba, t.flash * 8, 2);
        }
    }
    // Ink ribbons. Each pair of cubic outlines is traced in blade-local coordinates.
    struct Curve {
        Vec a, b, c, d;
        Vec at(float s) const {
            float r = 1 - s, u = r * r * r, v = 3 * r * r * s, w = 3 * r * s * s, z = s * s * s;
            return {a.x * u + b.x * v + c.x * w + d.x * z, a.y * u + b.y * v + c.y * w + d.y * z};
        }
    };
    void trail(const Motion &m, const Action &cut, float scale = 1) {
        if (cut.tick < 5 || cut.tick > 25)
            return;
        auto arm = stance(m, cut, m.x * m.face, m.y).arm;
        // Keep the stroke attached to the scaled hand, retaining its full reach.
        arm.point.x = mix(m.x * m.face, arm.point.x, scale);
        arm.point.y = mix(m.y, arm.point.y, scale);
        float a = atan2f(arm.s, arm.c) + .89f, co = cosf(a), si = sinf(a);
        float opacity = 1 - Motion::ease((cut.tick - 16) / 9.f);
        float reach = limit(.08f + cut.sweep() * 1.6f, 0, 1);
        // Flecks peel away from the leading edge at different points of the sweep.
        for (int i = 0; i < 9; i++) {
            float t = (cut.tick - 5 - i) / 14.f;
            if (t <= 0 || t >= 1)
                continue;
            float theta = a - cut.arc() * t * .86f;
            float r = 157 + (i * 17) % 44 + t * 32;
            int x = int((arm.point.x + r * cosf(theta)) * m.face) - cx,
                y = int(arm.point.y + r * sinf(theta)) - cy;
            diamond(x, y, 2 + i % 3, 4 + i % 5, i % 3 ? 0xfaffeb : 0xffcf81, int(245 * sinf(pi * t)));
        }
        // Long horizontal brush tip with a swept-back fork and two hairlines.
        auto brush = [&](Curve outside, Curve inside, int col, int alpha) {
            auto world = [&](Vec p) {
                float q = reach * cut.arc() / 1.38f;
                float x = mix(159, p.x, q * q), y = p.y * q;
                if (cut.kind == Cut::Across) {
                    x = mix(159, p.x, reach);
                    y = p.y * reach;
                }
                return Vec{((arm.point.x + x * co - y * si) * m.face - cx) * zoom,
                           (arm.point.y + x * si + y * co - cy) * zoom};
            };
            Vec upper{}, lower{};
            for (int i = 0; i <= 96; i++) {
                float s = i / 96.f;
                Vec p = world(outside.at(s)), q = world(inside.at(s));
                if (i) {
                    // Scan-convert both edges of each quadrilateral at pixel centers.
                    Vec pts[] = {upper, p, q, lower, upper};
                    int lo = height, hi = 0;
                    for (int k = 0; k < 4; k++) {
                        int y = int(pts[k].y);
                        if (y < lo)
                            lo = y;
                        if (y > hi)
                            hi = y;
                    }
                    for (int j = lo; j <= hi; j++) {
                        float l = width, r = -1;
                        for (int k = 0; k < 4; k++) {
                            auto b = pts[k], c = pts[k + 1];
                            if ((b.y > j + .5f) == (c.y > j + .5f))
                                continue;
                            float x = mix(b.x, c.x, (j + .5f - b.y) / (c.y - b.y));
                            if (x < l)
                                l = x;
                            if (x > r)
                                r = x;
                        }
                        for (int x = int(l + .5f); x < int(r + .5f); x++)
                            screenPixel(x, j, col, int(alpha * opacity * (1 - .65f * s * s)));
                    }
                }
                upper = p;
                lower = q;
            }
        };
        if (cut.kind == Cut::Across) {
            brush({{220, -13}, {155, -69}, {36, -114}, {-87, -50}},
                  {{123, 13}, {32, -44}, {38, -94}, {-87, -50}}, 0x258397, 190);
            brush({{218, -13}, {144, -76}, {-15, -94}, {-72, -52}},
                  {{150, 7}, {107, -18}, {54, -99}, {-72, -52}}, 0x65e8de, 254);
            brush({{218, -13}, {154, -62}, {45, -87}, {-31, -70}},
                  {{160, 1}, {109, -43}, {45, -82}, {-31, -70}}, 0xfffee4, 256);
            brush({{210, -25}, {180, -59}, {62, -106}, {-20, -89}},
                  {{210, -25}, {174, -53}, {67, -101}, {-20, -89}}, 0xafffff, 250);
            brush({{208, -4}, {169, -2}, {132, -19}, {95, -29}}, {{163, 6}, {151, -1}, {129, -12}, {95, -29}},
                  0xffefb1, 228);
            return;
        }
        if (cut.kind == Cut::Down) {
            brush({{191, 14}, {238, -115}, {93, -192}, {-24, -204}},
                  {{138, 6}, {162, -42}, {119, -172}, {-24, -204}}, 0x268a94, 192);
            brush({{196, 21}, {211, -65}, {154, -172}, {20, -192}},
                  {{139, 3}, {168, -56}, {140, -160}, {20, -192}}, 0x69e5dc, 246);
            brush({{196, 21}, {184, -76}, {154, -144}, {55, -182}},
                  {{159, 4}, {179, -62}, {145, -147}, {55, -182}}, 0xfffee6, 256);
            brush({{197, -8}, {231, -109}, {109, -223}, {-21, -216}},
                  {{197, -8}, {219, -112}, {102, -215}, {-21, -216}}, 0xfaffea, 230);
            brush({{151, 1}, {150, -18}, {134, -114}, {113, -136}},
                  {{125, -6}, {147, -18}, {134, -112}, {113, -136}}, 0xffcf88, 236);
            return;
        }
        brush({{192, 7}, {198, -107}, {121, -192}, {26, -185}},
              {{90, -1}, {114, -72}, {104, -147}, {26, -185}}, 0x236a85, 135);
        brush({{187, 3}, {185, -118}, {116, -173}, {30, -185}},
              {{113, 0}, {136, -81}, {119, -148}, {30, -185}}, 0x5ad9d4, 214);
        brush({{179, 0}, {175, -107}, {116, -165}, {39, -181}},
              {{142, 0}, {165, -94}, {123, -158}, {39, -181}}, 0xfffee4, 255);
        brush({{190, -32}, {188, -108}, {112, -207}, {-6, -198}},
              {{190, -32}, {178, -108}, {118, -197}, {-6, -198}}, 0xb6fffa, 248);
        brush({{147, 0}, {141, -60}, {143, -88}, {89, -139}}, {{123, -3}, {141, -46}, {132, -91}, {89, -139}},
              0xe4ffff, 230);
        brush({{114, -22}, {115, -51}, {120, -87}, {72, -116}},
              {{114, -22}, {111, -51}, {116, -86}, {72, -116}}, 0xffce88, 240);
    }
    void debug(const Motion &m, const Combat &fight) {
        if (!fight.lab.boxes)
            return;
        if (!m.arena)
            for (auto &t : fight.targets)
                disc(int(t.x) - cx, int(t.y) - cy, 46, 0xffb867, 256, 2);
        int x = int(m.x) - cx, y = int(m.y) - cy;
        for (int i = -47; i <= 47; i++) {
            pixel(x + i, y, 0x68f7ed);
            pixel(x + i, y - 272, 0x68f7ed);
        }
        for (int i = 0; i <= 272; i++) {
            pixel(x - 47, y - i, 0x68f7ed);
            pixel(x + 47, y - i, 0x68f7ed);
        }
        if (!fight.action.active())
            return;
        auto b = fight.blade;
        int rr = fight.lab.edge;
        for (int j = int(fminf(b.grip.y, b.tip.y)) - rr; j <= fmaxf(b.grip.y, b.tip.y) + rr; ++j)
            for (int i = int(fminf(b.grip.x, b.tip.x)) - rr; i <= fmaxf(b.grip.x, b.tip.x) + rr; ++i) {
                auto p = Combat::nearest(b, i, j);
                float d = hypotf(p.x - i, p.y - j);
                if (d <= rr + 1)
                    pixel(i - cx, j - cy, 0xff4465, d >= rr - 1 ? 256 : 106);
            }
    }
    // Five-bit rows for a tiny panel with no font runtime.
    void text(int x, int y, const char *s, int col, int size = 3) {
        static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -";
        static const unsigned char font[][7] = {{14, 17, 17, 31, 17, 17, 17},
                                                {30, 17, 17, 30, 17, 17, 30},
                                                {15, 16, 16, 16, 16, 16, 15},
                                                {30, 17, 17, 17, 17, 17, 30},
                                                {31, 16, 16, 30, 16, 16, 31},
                                                {31, 16, 16, 30, 16, 16, 16},
                                                {15, 16, 16, 23, 17, 17, 15},
                                                {17, 17, 17, 31, 17, 17, 17},
                                                {14, 4, 4, 4, 4, 4, 14},
                                                {7, 2, 2, 2, 2, 18, 12},
                                                {17, 18, 20, 24, 20, 18, 17},
                                                {16, 16, 16, 16, 16, 16, 31},
                                                {17, 27, 21, 21, 17, 17, 17},
                                                {17, 25, 25, 21, 19, 19, 17},
                                                {14, 17, 17, 17, 17, 17, 14},
                                                {30, 17, 17, 30, 16, 16, 16},
                                                {14, 17, 17, 17, 21, 18, 13},
                                                {30, 17, 17, 30, 20, 18, 17},
                                                {15, 16, 16, 14, 1, 1, 30},
                                                {31, 4, 4, 4, 4, 4, 4},
                                                {17, 17, 17, 17, 17, 17, 14},
                                                {17, 17, 17, 17, 17, 10, 4},
                                                {17, 17, 17, 21, 21, 21, 10},
                                                {17, 17, 10, 4, 10, 17, 17},
                                                {17, 17, 10, 4, 4, 4, 4},
                                                {31, 1, 2, 4, 8, 16, 31},
                                                {14, 17, 19, 21, 25, 17, 14},
                                                {4, 12, 4, 4, 4, 4, 14},
                                                {14, 17, 1, 2, 4, 8, 31},
                                                {30, 1, 1, 14, 1, 1, 30},
                                                {2, 6, 10, 18, 31, 2, 2},
                                                {31, 16, 16, 30, 1, 1, 30},
                                                {14, 16, 16, 30, 17, 17, 14},
                                                {31, 1, 2, 4, 8, 8, 8},
                                                {14, 17, 17, 14, 17, 17, 14},
                                                {14, 17, 17, 15, 1, 1, 14},
                                                {},
                                                {0, 0, 0, 31}};
        for (; *s; s++, x += 6 * size) {
            int k = 0;
            while (alphabet[k] && alphabet[k] != *s)
                ++k;
            if (!alphabet[k])
                continue;
            for (int i = 0; i < 7 * size; i++)
                for (int j = 0; j < 5 * size; j++)
                    if (font[k][i / size] & (16 >> (j / size)))
                        pixel(x + j, y + i, col);
        }
    }
    void panel(const Settings &lab, const Vitality &life) {
        if (!lab.open)
            return;
        int x = width - 550, y = 54;
        for (int i = 0; i < 659; i++)
            for (int j = 0; j < 500; j++)
                pixel(x + j, y + i, i < 3 ? 0xecc782 : 0x0d1927, 237);
        text(x + 24, y + 24, "LAB  -  TRAVESSIA", 0xffe1a2);
        const char *names[] = {"HITSTOP MS", "TREMOR PX", "RAIO PX", "VOLUME",   "DASH SOLO", "DASH AR",
                               "DESLIZE",    "IMPULSO",   "RECUO",   "VIDA MAX", "LUME",      "HP DEBUG"};
        int values[] = {int(lab.stop * 1000 / 120.f + .5f),
                        lab.shake,
                        lab.edge,
                        lab.volume,
                        lab.rush,
                        lab.flight,
                        lab.slide,
                        lab.kick,
                        lab.recoil,
                        lab.capacity,
                        life.energy,
                        lab.foeHud};
        int maxs[] = {100, 12, 25, 100, 2400, 2400, 400, 1250, 950, Vitality::slots, Vitality::capacity, 1};
        for (int i = 0; i < Settings::rows; i++) {
            int yy = y + 75 + i * 41, clr = lab.cursor == i ? 0x75ffec : 0xdcdde1;
            text(x + 24, yy, names[i], clr);
            char n[8];
            snprintf(n, sizeof n, "%3d", values[i]);
            text(x + 380, yy, n, clr);
            line(x + 230, yy + 10, x + 350, yy + 10, 0x3b5067, 256, 2);
            diamond(x + 230 + 120 * values[i] / maxs[i], yy + 10, 5, 8, clr);
        }
#ifdef PS4
        text(x + 26, y + 617, "L2 CURA   CIRCULO DANO   L3 REINICIAR", 0x86d6db, 2);
#else
        text(x + 26, y + 617, "Q CURA    H DANO    R REINICIAR", 0x86d6db, 2);
#endif
        text(x + 26, y + 586, "CIMA BAIXO   -   ESQ DIR", 0xeac290, 2);
    }
    // World-anchored strands unwind from each dash sample. Color follows the takeoff surface.
    void spectral(const Motion &m) {
        // One flowing wake between the oldest and newest samples; fade in world space.
        const Motion::Echo *head = nullptr, *tail = nullptr;
        for (const auto &e : m.echoes)
            if (e.life) {
                if (!head || e.life > head->life)
                    head = &e;
                if (!tail || e.life < tail->life)
                    tail = &e;
                int id = int(&e - m.echoes);
                float t = 1 - e.life / 18.f;
                int x = int(e.x - 65 * e.face * t) - cx,
                    y = int(e.y - 58 - (id * 37) % 112 - t * t * 85) - cy;
                diamond(x, y, 2 + id % 3, 5 + id % 5, id % 3 ? 0xfffbdb : 0x9dfaff, int(226 * (1 - t)));
            }
        if (head) {
            float strength = head->life / 18.f;
            int length = project(int(fabsf(head->x - tail->x)) + 55);
            for (int strand = 0; strand < 5; strand++) {
                int col = strand == 3 ? 0xffedaf
                          : head->air ? (strand % 2 ? 0xbcd8ff : 0x7661e8)
                                      : (strand % 2 ? 0xa4ffec : 0x118ca0);
                for (int k = 0; k < length; ++k) {
                    float u = k / float(length);
                    float t = pi * u;
                    int x = project(int(head->x - head->face * 40) - cx) - head->face * k;
                    int y = int(head->y - 75 - 19 * strand + u * (22 - 10 * strand) +
                                (11 + 14 * u) * sinf(t * 1.73f + strand * .78f + m.time * 14) - 36 * u * u) -
                            cy;
                    y = project(y);
                    float radius =
                        zoom * (strand % 2 ? 4 : 13) * (1 - u) * (.8f + .45f * sinf(t * 2 + strand));
                    int alpha = int(207 * strength * (1 - u * u));
                    for (int j = -int(radius); j <= radius; j++)
                        screenPixel(x, y + j, col, int(alpha * (1 - abs(j) / (radius + 1))));
                    if (strand == 2 || strand == 1)
                        screenPixel(x, y - int(radius), 0xeefffe, alpha);
                }
            }
        }
        if (m.wall || m.kickAge) {
            int dir = m.wall ? m.wall : m.lastWall;
            int x = int(m.wall ? m.x + dir * Motion::half : m.kickX) - cx;
            int y = int(m.wall ? m.y : m.kickY) - cy;
            for (int j = 0; j < 12; j++) {
                float t = m.wall ? fmodf(m.time * 3 + j * .31f, 1.f) : 1 - m.kickAge / 32.f;
                int X = x - dir * int(t * (m.wall ? 28 : 110) * (1 + .55f * cosf(j * 5)));
                int Y = y - 25 - int((m.wall ? 120 : -90) * t + 25 * sinf(j * 8));
                line(X, Y, X + dir * (m.wall ? 3 : 14), Y + (m.wall ? 11 : -9), j % 2 ? 0x88fff8 : 0xffdc98,
                     int(215 * (1 - t)), 1);
                diamond(X, Y, 2, 5, 0xfff9cf, int(240 * (1 - t)));
            }
        }
    }
    void recoil(const Motion &m) {
        if (!m.stun)
            return;
        float u = 1 - m.stun / 26.f;
        int x = int(m.hitX) - cx, y = int(m.hitY) - cy - 135;
        for (int j = 0; j < 15; j++) {
            float a = 2 * pi * j / 15 + .18f;
            float r = (1 - (1 - u) * (1 - u)) * (95 + j % 4 * 23);
            int X = x + int(r * cosf(a)), Y = y + int(r * sinf(a));
            line(X, Y, X + int(36 * (1 - u) * cosf(a)), Y + int(36 * (1 - u) * sinf(a)),
                 j % 2 ? 0xff8b79 : 0xffdfb4, int(225 * (1 - u)), 1);
            diamond(X, Y, 3, 7, 0xffeed9, int(225 * (1 - u)));
        }
        if (u < .36f) {
            int f = int(245 * (1 - u / .36f));
            diamond(x, y, 12, 105, 0xffbc85, f);
            diamond(x, y, 93, 9, 0xffffef, f);
        }
    }
    void effects(const Combat &c) {
        for (auto &p : c.sparks)
            if (p.age) {
                int x = int(p.x) - cx, y = int(p.y) - cy;
                int a = p.age < 12 ? p.age * 20 : 240;
                line(x, y, x - int(p.vx * .033f), y - int(p.vy * .033f), p.vx > 0 ? 0xffcb73 : 0xb7fffc, a,
                     1);
                diamond(x, y, 2, 4, 0xfffce0, a);
            }
        if (c.flash) {
            int x = int(c.point.x) - cx, y = int(c.point.y) - cy, n = c.flash;
            if (c.impactCut!=Cut::None) {
                bool lift = c.impactCut == Cut::Up, crush = c.impactCut == Cut::Down;
                unsigned col = lift ? 0x88fdf7 : crush ? 0xff9255 : 0xffda75;
                float angle = lift ? -1.39f : crush ? 1.24f : -.24f;
                float strength = c.lethal ? 1.45f : 1.f;
                for (int j = -5; j <= 5; j++) {
                    float reach = (6 - abs(j)) * n * 1.48f * strength;
                    int dx = int(reach * cosf(angle) * c.impactDirection), dy = int(reach * sinf(angle));
                    int u = x + int(-j * sinf(angle)), v = y + int(j * cosf(angle) * c.impactDirection);
                    line(u - dx, v - dy, u + dx, v + dy, j ? col : 0xffffeb, n * 19);
                }
                disc(x, y, 10 + int(strength * (13 - n) * 8), col, n * 14, 2);
            }
            for (int k = 0; k < 6; k++) {
                float a = k * pi / 3 + .35f;
                float r = 22 + (12 - n) * 4;
                line(x + int(r * cosf(a)), y + int(r * sinf(a)), x + int((r + 2 * n) * cosf(a)),
                     y + int((r + 2 * n) * sinf(a)), 0xfff3ac, n * 18, 1);
            }
            diamond(x, y, 7, n * 5, 0xffdfa0, n * 17);
            diamond(x, y, n * 7, 6, 0xffdfa0, n * 17);
            diamond(x, y, n, 4 * n, 0xffffed, n * 21);
            diamond(x, y, 4 * n, n, 0xffffed, n * 21);
        }
    }
};
