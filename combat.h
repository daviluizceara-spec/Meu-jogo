#pragma once
#include "motion.h"

enum class Cut { None, Across, Up, Down };
struct Action {
    Cut kind = Cut::None;
    int direction = 1, tick = 0;
    bool aerial = false;
    float clearance = 1;
    bool active() const { return kind != Cut::None && tick >= 5 && tick <= 17; }
    float sweep() const { return Motion::ease((tick - 4) / 14.f); }
    float weight() const {
        if (kind == Cut::None)
            return 0;
        return Motion::ease(tick / 5.f) * (1 - Motion::ease((tick - 19) / 19.f));
    }
    float lean() const {
        if (kind == Cut::Down)
            return weight() * mix(-.17f, .30f, sweep());
        if (kind == Cut::Up)
            return weight() * mix(.22f, -.155f, sweep());
        return weight() * mix(-.16f, .31f, sweep());
    }
    float dip() const {
        if (kind == Cut::Down)
            return weight() * mix(-4, aerial ? 3 : 19, sweep());
        if (kind == Cut::Up)
            return weight() * mix(23, -4, sweep());
        return weight() * mix(17, 8, sweep());
    }
    float angle() const {
        if (kind == Cut::Down)
            return mix(-1.36f, aerial ? mix(-.25f, .86f, clearance) : -.15f, sweep());
        if (kind == Cut::Up)
            return mix(-.31f, -2.39f, sweep());
        return mix(-1.72f, -.61f, sweep());
    }
    float arc() const {
        if (kind == Cut::Down)
            return 1.38f;
        if (kind == Cut::Up)
            return -1.38f;
        return .9f;
    }
};
struct Point2 {
    float x, y;
};
struct Blade {
    Point2 grip, tip;
};
struct Target {
    float x, y;
    int hits = 0, flash = 0;
    bool struck = false;
};
struct Shard {
    float x, y, vx, vy;
    int age = 0;
};
struct Settings : Tuning {
    static constexpr int rows = 9;
    int stop = 5, shake = 5, edge = 12, volume = 75;
    bool boxes = false, open = false;
    int cursor = 0;
    void change(int dir) {
        int *items[] = {&stop, &shake, &edge, &volume, &rush, &flight, &slide, &kick, &recoil};
        const int bounds[] = {12, 12, 25, 100, 2400, 2400, 400, 1250, 950};
        const int minimum[] = {0, 0, 0, 0, 950, 950, 60, 800, 250};
        const int steps[] = {1, 1, 1, 5, 50, 50, 25, 30, 50};
        *items[cursor] = int(limit(*items[cursor] + dir * steps[cursor], minimum[cursor], bounds[cursor]));
    }
};
struct Combat {
    Settings lab;
    Action action;
    Target targets[4] = {{620, 773}, {925, 575}, {1525, 603}, {1940, 380}};
    Shard sparks[64]{};
    unsigned nextSpark = 0;
    int freeze = 0, shakeLife = 0, queue = 0;
    int pendingFace = 1;
    Cut pending = Cut::None;
    bool jumpQueued = false, dashQueued = false, hurtQueued = false;
    unsigned seed = 41;
    int sounds = 0;
    Blade blade{};
    int flash = 0;
    Point2 point{};
    float noise() {
        seed = seed * 1664525u + 1013904223u;
        return float(seed >> 16) / 65536;
    }
    void impact(Target &target, Point2 pos) {
        point = pos;
        target.struck = true;
        target.hits++;
        target.flash = 24;
        freeze = lab.stop;
        shakeLife = 15;
        flash = 12;
        sounds |= 8;
        for (int i = 0; i < 23; ++i) {
            auto &s = sparks[nextSpark++ % 64];
            float a = noise() * 2 * pi;
            float speed = 145 + noise() * 470;
            s = {pos.x, pos.y, cosf(a) * speed, sinf(a) * speed - 80, 18 + int(21 * noise())};
        }
    }
    static Point2 nearest(Blade b, float x, float y) {
        float dx = b.tip.x - b.grip.x, dy = b.tip.y - b.grip.y;
        float t = limit(((x - b.grip.x) * dx + (y - b.grip.y) * dy) / (dx * dx + dy * dy + .0001f), 0, 1);
        return {b.grip.x + dx * t, b.grip.y + dy * t};
    }
    void collide(Blade current) {
        if (action.active()) {
            for (auto &t : targets)
                if (!t.struck) {
                    for (int k = 1; k <= 4; ++k) {
                        float u = action.tick == 5 ? 1 : k * .25f;
                        Blade b{{mix(blade.grip.x, current.grip.x, u), mix(blade.grip.y, current.grip.y, u)},
                                {mix(blade.tip.x, current.tip.x, u), mix(blade.tip.y, current.tip.y, u)}};
                        auto p = nearest(b, t.x, t.y);
                        float dist = hypotf(p.x - t.x, p.y - t.y);
                        if (dist <= 46 + lab.edge) {
                            impact(t, p);
                            break;
                        }
                    }
                }
        }
        blade = current;
    }
    void step(Motion &m, Input input, Cut request);
};
