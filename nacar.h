#pragma once
#include "vespera.h"

// The bell floats independently of its pendulous fronds. Only the extended
// needle is dangerous. Lock both heading and altitude before the thrust.
struct Nacar {
    enum Phase { Drift, Wake, Pursue, Prime, Jet, Recoil, Orbit, Wound, Shatter, Gone };
    enum Cue { Call = 1 << 21, Draw = 1 << 22, Pierce = 1 << 23, Chink = 1 << 24, Burst = 1 << 25 };
    static constexpr int warning = 46, rush = 21, health = 3;
    Phase phase = Drift;
    float x = 600, y = 443, vx = 0, vy = 0, time = 0, beat = 0, startX = 0, startY = 0, goalX = 0, goalY = 0;
    float lean = 0, flow = 0, recoilAngle = 0;
    int age = 0, face = 1, hp = health, patrol = 1, repel = 1;
    float base = 0, right = room, origin = 0;
    bool spent = false, tagged = false, airHit = false;
    Cut reaction = Cut::None;
    bool alive() const { return hp > 0; }
    bool committed() const { return phase == Prime || phase == Jet; }
    bool dangerous() const { return phase == Jet && age >= 4 && age <= 19; }
    float progress(float n) const { return Motion::ease(age / n); }
    float gather() const { return phase == Prime ? progress(38) : phase == Jet ? 1 - progress(9) : 0; }
    float reach() const { return phase == Jet ? progress(5) : phase == Recoil ? 1 - progress(14) : 0; }
    float hurtPose() const { return phase == Wound ? progress(6) * (1 - Motion::ease((age - 6) / 24.f)) : 0; }
    float tip() const { return 40 + 109 * reach(); }
    float tilt() const { return lean + .06f * sinf(beat - .5f) + recoilAngle * hurtPose(); }
    Point2 at(float a, float b) const {
        float r = tilt();
        return {x + face * (a * cosf(r) - b * sinf(r)), y + a * sinf(r) + b * cosf(r)};
    }
    Disc body(int i) const {
        if (i == 0)
            return {at(0, -33), 69};
        if (i == 1)
            return {at(0, 11), 65};
        return {at(0, 52), 32};
    }
    Point2 edge(int i) const { return {x + face * (i == 0 ? 50 : i == 1 ? 94 : tip()), y + 12}; }
    void enter(Phase p) {
        phase = p;
        age = 0;
        startX = x;
        startY = y;
    }
    int hurt(int dir, Cut kind, bool air) {
        if (tagged || !alive())
            return 0;
        tagged = true;
        airHit = air;
        repel = dir;
        reaction = kind;
        recoilAngle = kind == Cut::Up ? -.56f : kind == Cut::Down ? .56f : .40f * dir * face;
        vx = dir * (kind == Cut::Across ? (air ? 940 : 740) : 370);
        vy = kind == Cut::Down ? 620 : kind == Cut::Up ? -960 : air ? -420 : -230;
        enter(--hp ? Wound : Shatter);
        return hp ? Chink : Burst;
    }
    void driftTo(float X, float Y, float speed) {
        vx = approach(vx, limit(5 * (X - x), -speed, speed), 22);
        vy = approach(vy, limit(6 * (Y - y), -510, 510), 21);
        x += vx * dt;
        y += vy * dt;
    }
    void circle(const Motion &m, const Vespera &v) {
        // Pass overhead to the free flank. Do not crowd the moth at a wall.
        int side = v.alive() && fabsf(v.x - m.x) < 780 ? (v.x > m.x ? -1 : 1) : (m.x > x ? 1 : -1);
        if (m.x + side * 460 < 160 || m.x + side * 460 > right - 160)
            side = -side;
        goalX = limit(m.x + side * 460, 160, right - 160);
        goalY = base + 480;
        enter(Orbit);
    }
    int step(const Motion &m, const Vespera &v, bool clear) {
        if (phase == Gone)
            return 0;
        ++age;
        time += dt;
        beat += dt * (phase == Prime ? 17 : phase == Pursue ? 11 : 6);
        float dx = m.x - x, d = fabsf(dx), oldX = x;
        if (m.mapW && (fabsf(m.y - y) > 840 || !m.clearLine(x, y, m.x, m.y - 136))) {
            d = 10000;
            clear = false;
        }
        int dir = dx >= 0 ? 1 : -1, cue = 0, priorFace = face;
        bool nearMoth = v.alive() && fabsf(v.x - x) < 305 && fabsf(v.y - y) < 248;
        switch (phase) {
        case Drift:
            if (x > right - 400 || x < 400 || age >= 305 || (m.mapW && (x - origin) * patrol > 505)) {
                patrol = x < 400 ? 1 : x > right - 400 ? -1 : -patrol;
                age = 0;
            }
            face = patrol;
            driftTo(x + patrol * 130, base + 453 + 89 * sinf(time * 2.2f), 173);
            if (d < 784) {
                face = dir;
                enter(Wake);
                cue = Call;
            }
            break;
        case Wake:
            x = startX - face * 27 * progress(32);
            y = startY - 43 * sinf(pi * age / 32);
            if (age >= 32) {
                vx = vy = 0;
                enter(Pursue);
            }
            break;
        case Pursue: {
            if (d > 1570) {
                patrol = dir;
                enter(Drift);
                break;
            }
            if (d > 54)
                face = dir;
            bool flankOpen = m.x + dir * 460 >= 160 && m.x + dir * 460 <= right - 160;
            if (nearMoth && (m.x - v.x) * dx > 0 && flankOpen) {
                circle(m, v);
                break;
            }
            float line = limit(m.y - 155, base + 424, base + 733);
            float lane = clear ? line : line - 112 + 18 * sinf(beat);
            float stand = clear ? 365 : 465;
            driftTo(limit(m.x - face * stand, 126, right - 126), lane + 15 * sinf(beat), 715);
            if (clear && age >= 16 && d < 488 && fabsf(y - line) < 105) {
                if (d < 118) {
                    circle(m, v);
                    break;
                }
                face = dir;
                spent = false;
                goalY = line;
                goalX = limit(m.x - face * 89, 126, right - 126);
                enter(Prime);
                cue = Draw;
            }
            break;
        }
        case Prime:
            x = startX - face * 76 * gather();
            y = mix(startY, goalY, progress(33)) - 15 * sinf(pi * progress(warning));
            if (age >= warning) {
                enter(Jet);
                cue = Pierce;
            }
            break;
        case Jet:
            x = mix(startX, goalX, progress(rush));
            y = goalY;
            if (age >= rush)
                enter(Recoil);
            break;
        case Recoil:
            x = startX - face * (65 * progress(18) + 134 * Motion::ease((age - 25) / 22.f));
            y = startY - 96 * progress(47) + 24 * sinf(pi * progress(32));
            if (age >= 47)
                circle(m, v);
            break;
        case Orbit: {
            float t = progress(90);
            x = mix(startX, goalX, t);
            y = mix(startY, goalY, t) - 215 * sinf(pi * t);
            if (d > 95)
                face = dir;
            if (age >= 90) {
                vx = vy = 0;
                enter(Pursue);
            }
            break;
        }
        case Wound:
            x += vx * dt;
            y += vy * dt;
            vx *= .913f;
            vy *= .937f;
            if (age >= 31)
                circle(m, v);
            break;
        case Shatter:
            x += vx * dt;
            vx *= .924f;
            y = startY - 85 * progress(56) - 80 * Motion::ease((age - 56) / 62.f);
            if (age >= 118)
                enter(Gone);
            break;
        case Gone:
            break;
        }
        x = limit(x, 126, right - 126);
        y = limit(y, base + 190, base + 779);
        if (m.mapW) {
            for (auto b : m.layout()) {
                if (b.ledge || x + 88 <= b.x || x - 88 >= b.x + b.w || y + 110 <= b.y || y - 110 >= b.y + b.h)
                    continue;
                if (oldX + 88 <= b.x)
                    x = b.x - 88;
                else if (oldX - 88 >= b.x + b.w)
                    x = b.x + b.w + 88;
                else if (y < b.y + b.h * .5f)
                    y = b.y - 110;
                else
                    y = b.y + b.h + 110;
            }
        }
        if (face != priorFace) {
            flow = -flow;
            lean = -lean;
        }
        flow = mix(flow, limit((x - oldX) * face / 6, -1, 1), .12f);
        lean = mix(lean, .34f * flow - .25f * gather() + .47f * reach(), .14f);
        return cue;
    }
};
