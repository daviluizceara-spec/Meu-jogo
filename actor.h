#pragma once
#include "motion.h"
#include "combat.h"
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
struct Skeleton {
    float tilt, hip;
    Joint trunk, arm;
};
inline Skeleton stance(const Motion &m, const Action &cut, float x, float y) {
    float a = Motion::ease(m.air), run = m.sprint, step = m.stride * (1 - a);
    float wave = 2 * pi * m.phase, breath = cosf(m.time * 2 * pi / 2.5f);
    float age = 1 - m.impact;
    float squash = m.force * Motion::ease(age / .28f) * (1 - Motion::ease((age - .28f) / .72f));
    float rising = m.rise * a, falling = m.fall * a, apex = m.apex * a;
    float bob = step * (mix(6, 8, run) + mix(3, 7, run) * cosf(2 * wave - 1.9f));
    float tilt = .155f * run + .041f * m.stride + .095f * squash + .119f * m.lean + .041f * rising -
                 .075f * apex - .143f * falling + .058f * m.brace;
    float hip =
        y - 72 + bob + 16 * squash + 2 * (breath - 1) * (1 - step) + 5 * apex + 4 * rising - 2 * m.brace;
    float w = cut.weight();
    tilt += cut.lean();
    hip += cut.dip();
    Joint trunk(tilt, {164, 234}, {x, hip});
    float rest = tilt - .29f * run - .045f * step - .125f * rising - .20f * apex - .07f * falling -
                 .11f * m.lean + .085f * step * sinf(wave) - .29f * squash;
    return {tilt, hip, trunk,
            Joint(mix(rest, cut.angle(), w), {157, 173},
                  trunk.at(157 + (cut.kind == Cut::Up ? 11.f : 0.f) * w, 173))};
}
inline Blade weapon(const Motion &m, const Action &cut) {
    auto arm = stance(m, cut, m.x * cut.direction, m.y).arm;
    Vec a = arm.at(166, 222), b = arm.at(257, 296);
    return {{a.x * cut.direction, a.y}, {b.x * cut.direction, b.y}};
}
inline void Combat::step(Motion &m, Input input, Cut request) {
    if (shakeLife)
        --shakeLife;
    if (request != Cut::None) {
        pending = request;
        queue = 14;
    }
    if (freeze) {
        --freeze;
        jumpQueued |= input.tap || (input.jump && !m.held);
        return;
    }
    if (flash)
        --flash;
    for (auto &t : targets)
        if (t.flash)
            --t.flash;
    for (auto &s : sparks)
        if (s.age > 0) {
            --s.age;
            s.x += s.vx * dt;
            s.y += s.vy * dt;
            s.vx *= .965f;
            s.vy = s.vy * .97f + 6;
        }
    input.tap |= jumpQueued;
    jumpQueued = false;
    m.step(input);
    if (action.kind != Cut::None && ++action.tick >= 38)
        action = {};
    if (queue) {
        if (action.kind == Cut::None) {
            action = {pending, fabsf(input.axis) > .3f ? (input.axis > 0 ? 1 : -1) : m.face, 1, !m.grounded};
            for (auto &t : targets)
                t.struck = false;
            queue = 0;
        } else
            --queue;
    }
    // Turn the plunging arc into a low finish as the feet approach a landing.
    if (action.kind == Cut::Down && action.aerial)
        action.clearance = fminf(action.clearance, m.grounded ? 0 : 1 - m.brace);
    if (action.tick == 4)
        sounds |= action.kind == Cut::Down ? 4 : action.kind == Cut::Up ? 2 : 1;
    if (action.kind != Cut::None)
        collide(weapon(m, action));
}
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
    void draw(unsigned *fb, const Motion &m, const Action &cut = {}) {
        float x = (m.x - floorf(m.cam + .5f)) * m.face, y = m.y - floorf(m.camY + .5f);
        float a = Motion::ease(m.air), run = m.sprint, step = m.stride * (1 - a);
        float wave = 2 * pi * m.phase;
        auto pose = stance(m, cut, x, y);
        float tilt = pose.tilt, hip = pose.hip;
        auto trunk = pose.trunk;
        float falling = m.fall * a, rising = m.rise * a;
        for (int j = 0; j < 2; j++) {
            auto &f = m.feet[j];
            float home = j ? 16 : -17;
            float foot = x + f.offset;
            float ankle = y - 6.5f - f.lift;
            Vec root = {x + home * .36f, hip - 3};
            float vx = foot - root.x, vy = ankle - root.y;
            float len = limit(sqrtf(vx * vx + vy * vy), .1f, 200);
            float bend =
                sqrtf(limit(34 * 34 - .25f * len * len, 0, 1156)) * limit(step + a + m.impact + .1f, 0, 1);
            Vec knee = {root.x + .5f * vx + bend * vy / len, root.y + .5f * vy - bend * vx / len};
            // Anchor the calf to the ankle and keep the knee inside its textured reach.
            float calf = hypotf(knee.x - foot, knee.y - ankle);
            if (calf > 35) {
                knee.x = foot + (knee.x - foot) * 35 / calf;
                knee.y = ankle + (knee.y - ankle) * 35 / calf;
            }
            float shin = atan2f(knee.x - foot, ankle - knee.y);
            float thigh = atan2f(root.x - knee.x, knee.y - root.y);
            auto &leg = piece[Leg];
            int shade = j ? 160 : 256;
            leg.paint(fb, Joint(thigh, {182, 269}, knee), m.face, 232, 272, shade);
            leg.paint(fb, Joint(shin, {182, 300}, {foot, ankle}), m.face, 262, 301, shade);
            leg.paint(fb, Joint(f.pitch, {182, 300}, {foot, ankle}), m.face, 296, 315, shade);
        }
        auto layer = [&](int part, float px, float py, float offset) {
            piece[part].paint(fb, Joint(tilt + offset, {px, py}, trunk.at(px, py)), m.face);
        };
        float flutter = .013f + .034f * fabsf(m.wind);
        float beat = m.time * 5;
        layer(Ribbon, 139, 130, .18f * m.lag + flutter * 1.45f * sinf(beat - .8f));
        layer(Rear, 146, 155, .085f * m.wind + flutter * sinf(beat - .4f));
        piece[Body].paint(fb, trunk, m.face);
        layer(Mantle, 166, 151, .060f * m.lag + flutter * .5f * sinf(beat));
        if (cut.kind != Cut::Up)
            piece[Arm].paint(fb, pose.arm, m.face);
        layer(Head, 185, 125, -.50f * tilt + .052f * (falling - rising) + .009f * step * cosf(2 * wave));
        if (cut.kind == Cut::Up)
            piece[Arm].paint(fb, pose.arm, m.face);
    }
};
