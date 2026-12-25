#pragma once
#include "motion.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
struct Vec {
    float x, y;
};
struct Joint {
    float c, s;
    Vec pivot, point;
    Joint(float a, Vec p, Vec q) : c(cosf(a)), s(sinf(a)), pivot(p), point(q) {}
    Vec at(float x, float y) const {
        x -= pivot.x;
        y -= pivot.y;
        return {point.x + x * c - y * s, point.y + y * c + x * s};
    }
};
// Premultiplied bilinear filtering without a floating point texture buffer.
inline unsigned blend2(unsigned a, unsigned b, unsigned f) {
    const unsigned mask = 0xff00ff;
    unsigned lo = (a & mask) * (256 - f) + (b & mask) * f;
    unsigned hi = ((a >> 8) & mask) * (256 - f) + ((b >> 8) & mask) * f;
    return ((lo >> 8) & mask) | (hi & 0xff00ff00);
}
struct Piece {
    int l, t, w, h;
    unsigned *pixels = nullptr;
    ~Piece() { free(pixels); }
    bool read(FILE *f) {
        int v[4];
        if (fread(v, 4, 4, f) != 4)
            return false;
        l = v[0];
        t = v[1];
        w = v[2];
        h = v[3];
        if (w < 2 || w > 320 || h < 2 || h > 320 || l < -1 || t < -1 || l > 315 || t > 315)
            return false;
        pixels = (unsigned *)malloc(w * h * 4);
        return pixels && fread(pixels, 4, w * h, f) == unsigned(w * h);
    }
    void paint(unsigned *fb, const Joint &bone, int face, int top = 0, int bottom = 320, int shade = 256) {
        int y0 = top > t ? top : t, y1 = bottom < t + h ? bottom : t + h;
        float xmin = 1e5, ymin = 1e5, xmax = -1e5, ymax = -1e5;
        for (int i = 0; i < 4; ++i) {
            Vec p = bone.at(i & 1 ? l : l + w, i & 2 ? y0 : y1);
            if (p.x < xmin)
                xmin = p.x;
            if (p.y < ymin)
                ymin = p.y;
            if (p.x > xmax)
                xmax = p.x;
            if (p.y > ymax)
                ymax = p.y;
        }
        int first = int(floorf(xmin));
        for (int y = int(ymin); y <= ymax; ++y) {
            if (y < 0 || y >= height)
                continue;
            float dx = first - bone.point.x, dy = y - bone.point.y;
            float u = bone.pivot.x + dx * bone.c + dy * bone.s - l;
            float v = bone.pivot.y - dx * bone.s + dy * bone.c - t;
            for (int x = first; x <= xmax; x++, u += bone.c, v -= bone.s) {
                int sx = x * face;
                if (sx < 0 || sx >= width || u < 0 || u >= w - 1 || v < y0 - t || v >= y1 - t || v >= h - 1)
                    continue;
                auto p = pixels + int(v) * w + int(u);
                if (!(p[0] | p[1] | p[w] | p[w + 1]))
                    continue;
                unsigned f = int(u * 256) & 255, g = int(v * 256) & 255;
                unsigned color = blend2(blend2(p[0], p[1], f), blend2(p[w], p[w + 1], f), g);
                unsigned &dst = fb[y * width + sx];
                unsigned a = color >> 24;
                if (shade != 256)
                    color = blend2(0, color, shade);
                dst = 0xff000000 | ((color & 0xffffff) + (blend2(dst, 0, a) & 0xffffff));
            }
        }
    }
};
struct Actor {
    enum { Head, Ribbon, Arm, Rear, Mantle, Body, Leg };
    Piece piece[7];
    bool load(const char *path) {
        FILE *f = fopen(path, "rb");
        if (!f)
            return false;
        bool ok = true;
        for (auto &p : piece)
            ok = ok && p.read(f);
        fclose(f);
        return ok;
    }
    void draw(unsigned *fb, const Motion &m) {
        float x = (m.x - m.cam) * m.face, y = m.y - m.camY;
        float a = m.air, run = m.sprint, step = m.stride * (1 - a);
        float wave = 2 * pi * m.phase, breath = cosf(m.time * 2 * pi / 2.5f);
        float squash = m.force * sinf(pi * m.impact);
        float bob = step * (mix(6, 11, run) + mix(3, 6, run) * cosf(2 * wave - 1.3f));
        float tilt = .17f * run + .052f * m.stride + .072f * squash - .12f * a * m.fall;
        float hip = y - 72 + bob + 13 * squash + 2 * (breath - 1) * (1 - step) + a * 4;
        Joint trunk(tilt, {164, 234}, {x, hip});
        for (int j = 0; j < 2; j++) {
            float ph = fmodf(m.phase + .5f * j, 1), duty = mix(.50f, .30f, run);
            float swing = limit((ph - duty) / (1 - duty), 0, 1);
            float span = mix(178, 310, run) * duty;
            // During stance the contact travels backward at ground speed.
            float travel = ph < duty ? span * (.5f - ph / duty) : -.5f * span * cosf(pi * swing);
            float lift = sinf(pi * swing) * mix(20, 40, run);
            float home = j ? 16 : -17;
            float foot = x + mix(home, travel + home * .24f, step);
            float ankle = y - 6.5f - lift * step;
            foot = mix(foot, x + (j ? mix(36, 23, m.fall) : mix(-43, -29, m.fall)), a);
            ankle -= a * (j ? mix(32, 9, m.fall) : mix(25, 39, m.fall));
            Vec root = {x + home * .76f, hip - 3};
            float vx = foot - root.x, vy = ankle - root.y;
            float len = limit(sqrtf(vx * vx + vy * vy), .1f, 200);
            float bend =
                sqrtf(limit(34 * 34 - .25f * len * len, 0, 1156)) * limit(step + a + squash + .1f, 0, 1);
            Vec knee = {root.x + .5f * vx + bend * vy / len, root.y + .5f * vy - bend * vx / len};
            float shin = atan2f(knee.x - foot, ankle - knee.y);
            float thigh = atan2f(root.x - knee.x, knee.y - root.y);
            auto &leg = piece[Leg];
            int shade = j ? 180 : 256;
            leg.paint(fb, Joint(thigh, {182, 267}, knee), m.face, 232, 269, shade);
            leg.paint(fb, Joint(shin, {182, 300}, {foot, ankle}), m.face, 264, 301, shade);
            leg.paint(fb,
                      Joint(.68f * step * sinf(pi * swing) * (1 - swing) + a * (j ? .10f : .55f), {182, 300},
                            {foot, ankle}),
                      m.face, 296, 315, shade);
        }
        auto layer = [&](int part, float px, float py, float offset) {
            piece[part].paint(fb, Joint(tilt + offset, {px, py}, trunk.at(px, py)), m.face);
        };
        float flutter = .013f + .034f * fabsf(m.wind);
        float beat = m.time * 5;
        layer(Ribbon, 139, 130, .14f * m.lag + flutter * 1.45f * sinf(beat - .8f));
        layer(Rear, 146, 155, .074f * m.wind + flutter * sinf(beat - .4f));
        piece[Body].paint(fb, trunk, m.face);
        layer(Mantle, 166, 151, .059f * m.wind + flutter * .5f * sinf(beat));
        layer(Arm, 157, 173,
              -.29f * run - .045f * step - .11f * a + .085f * step * sinf(wave) - .19f * squash);
        layer(Head, 185, 125, -.50f * tilt + .038f * a * (m.fall * 2 - 1) + .009f * step * cosf(2 * wave));
    }
};
