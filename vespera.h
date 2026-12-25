#pragma once
#include "motion.h"

struct Point2 {
    float x, y;
};
struct Blade {
    Point2 grip, tip;
};
struct Disc {
    Point2 center;
    float radius;
};

struct Vespera {
    enum Phase { Hover, Patrol, Notice, Hunt, Coil, Dive, Recover, Wound, Fall, Gone };
    enum Cue { Call = 128, Charge = 256, Slice = 512, Crack = 1024, Fade = 2048 };
    Phase phase = Hover;
    int age = 0, face = -1, hp = 4, unseen = 0, repel = 1;
    float x = 2650, y = 610, vx = 0, beat = 0, time = 0, startX = 0, startY = 0, distance = 0;
    bool spent = false, tagged = false;

    bool alive() const { return hp > 0; }
    bool dangerous() const { return phase == Dive && age >= 7 && age <= 33; }
    float progress(float end) const { return Motion::ease(age / end); }
    float coil() const { return phase == Coil ? progress(52) : phase == Dive ? 1 - progress(14) : 0; }
    float swing() const {
        return phase == Dive ? Motion::ease((age - 4) / 22.f) : phase == Recover ? 1 - progress(31) : 0;
    }
    float stagger() const { return phase == Wound ? sinf(pi * age / 30.f) : 0; }
    float fall() const { return phase == Fall ? progress(78) : 0; }
    float tilt() const {
        return .055f * sinf(time * 4) + .14f * coil() - .23f * swing() + .32f * stagger() - .85f * fall();
    }
    Point2 local(float dx, float dy, float angle) const {
        return {x - face * (dx * cosf(angle) - dy * sinf(angle)), y + dx * sinf(angle) + dy * cosf(angle)};
    }
    Point2 head() const { return local(-84, -9, tilt()); }
    Point2 hinge() const { return local(-44, 17, tilt()); }
    float hookAngle() const {
        return .29f + .08f * sinf(beat * .5f) - .34f * coil() + 1.09f * swing() + .69f * fall();
    }
    Point2 claw(float u, float v) const {
        auto h = hinge();
        auto p = local(u - 95, v - 58, hookAngle());
        return {h.x + p.x - x, h.y + p.y - y};
    }
    // The blade follows the two curved sections of the painted hook.
    Point2 edge(int i) const { return i == 0 ? claw(172, 145) : i == 1 ? claw(102, 192) : claw(22, 223); }
    Disc body(int i) const {
        if (i == 0)
            return {head(), 70};
        if (i == 1)
            return {{x, y}, 55};
        return {local(74, 3, tilt()), 40};
    }
    void enter(Phase next) {
        phase = next;
        age = 0;
        startX = x;
        startY = y;
    }
    int hurt(int direction) {
        tagged = true;
        repel = direction;
        vx = direction * 510;
        --hp;
        enter(hp ? Wound : Fall);
        return hp ? Crack : Fade;
    }
    int step(const Motion &m) {
        if (phase == Gone)
            return 0;
        ++age;
        time += dt;
        float dx = m.x - x, range = fabsf(dx);
        int toward = dx > 0 ? 1 : -1;
        int cue = 0;
        beat += dt * (phase == Notice ? 23 : phase == Hunt ? 16 : phase == Coil ? 5 : phase == Fall ? 3 : 10);
        float bob = 11 * sinf(time * 3.5f) + 4 * cosf(beat);
        if ((phase == Hover || phase == Patrol) && range < (dx * face >= 0 ? 815 : 410)) {
            face = toward;
            enter(Notice);
            cue = Call;
        }
        switch (phase) {
        case Hover:
            y = approach(y, 610 + bob, 1.3f);
            if (age >= 108)
                enter(Patrol);
            break;
        case Patrol:
            vx = approach(vx, face * 158.f, 6);
            x += vx * dt;
            y = approach(y, 606 + bob, 1.6f);
            if ((x < 1950 && face < 0) || (x > 3030 && face > 0) || age >= 320) {
                face = x < 1950 ? 1 : x > 3030 ? -1 : -face;
                vx = 0;
                enter(Hover);
            }
            break;
        case Notice:
            y = startY - 38 * sinf(pi * age / 44.f);
            if (age >= 44)
                enter(Hunt);
            break;
        case Hunt:
            unseen = range > 1230 ? unseen + 1 : 0;
            if (unseen > 100) {
                face = x > 2400 ? -1 : 1;
                enter(Patrol);
                break;
            }
            face = toward;
            vx = approach(vx, face * 417.f, 13);
            x += vx * dt;
            y = approach(y, 657 + bob, 2.2f);
            if (range < 470 && age > 12) {
                distance = limit(range - 80, 104, 400);
                vx = 0;
                spent = false;
                enter(Coil);
                cue = Charge;
            }
            break;
        case Coil:
            x = startX - face * 74 * coil();
            y = startY - 85 * coil();
            if (age >= 64) {
                enter(Dive);
                cue = Slice;
            }
            break;
        case Dive:
            x = startX + face * distance * progress(35);
            y = mix(startY, 708, progress(23));
            if (age >= 37)
                enter(Recover);
            break;
        case Recover:
            y = mix(startY, 650 + bob, Motion::ease((age - 39) / 41.f));
            if (age >= 82)
                enter(Hunt);
            break;
        case Wound:
            x += vx * dt;
            vx *= .91f;
            y = mix(startY, 655, progress(30)) - 38 * stagger();
            if (age >= 30)
                enter(Hunt);
            break;
        case Fall:
            x += vx * dt;
            vx *= .94f;
            y = mix(startY, 739, fall()) - 56 * sinf(pi * fall());
            if (age >= 117)
                enter(Gone);
            break;
        case Gone:
            break;
        }
        x = limit(x, 180, room - 180);
        return cue;
    }
};
