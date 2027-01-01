#pragma once
#include "encounter.h"

enum class Cut { None, Across, Up, Down };

struct Vespera {
    enum Phase { Hover, Patrol, Notice, Hunt, Coil, Dive, Recover, Wound, Fall, Gone, BreakAway };
    enum Cue {
        Call = 128,
        Charge = 256,
        Slice = 512,
        Crack = 1024,
        Fade = 2048,
        Lift = 4096,
        Crush = 8192,
        Flutter = 16384,
        Scatter = 32768,
        High = 65536,
        Answer = 131072
    };
    Phase phase = Hover;
    int age = 0, face = -1, hp = 4, unseen = 0, repel = 1;
    float x = 2650, y = 610, vx = 0, beat = 0, time = 0, startX = 0, startY = 0, distance = 0;
    float origin = 2490, left = 180, right = room - 180, base = 0;
    bool spent = false, tagged = false;

    // Choose a line once at the wind-up. A late dodge cannot bend the dive.
    bool high = false, airHit = false, returning = false, perched = false;
    float liftOff = 0;
    bool backswing() const { return returning && (phase == Coil || phase == Dive); }
    Cut reaction = Cut::None;
    int escape = 222, windup = 64, recovery = 82, woundLength = 30, recent = 0, combo = 0, turn = 0;
    float setback = 74, lineY = 704, moveLean = 0, pulse = 0, inheritedCoil = 0, inheritedSwing = 0;
    Point2 wake[10]{};
    int samples = 0;

    bool alive() const { return hp > 0; }
    bool dangerous() const { return phase == Dive && age >= (high || returning ? Encounter::mothDiveLifted : Encounter::mothDiveFirst) &&
               age <= Encounter::mothDiveLast; }
    float progress(float end) const { return Motion::ease(age / end); }
    float release() const { return phase == Recover ? progress(recovery) : 0; }
    float coil() const {
        if (phase == Coil)
            return progress(windup * .79f);
        if (phase == Dive)
            return 1 - progress(13);
        if (phase == Wound || phase == Fall)
            return inheritedCoil * (1 - progress(12));
        return 0;
    }
    float swing() const {
        if (phase == Coil && returning)
            return 1 - progress(17);
        if (phase == Dive)
            return Motion::ease((age - 4) / 20.f);
        if (phase == Recover)
            return 1 - Motion::ease((age - 7) / (recovery * .42f));
        if (phase == Wound || phase == Fall)
            return inheritedSwing * (1 - progress(12));
        return 0;
    }
    float stagger() const {
        return phase == Wound ? progress(7) * (1 - Motion::ease((age - 7) / float(woundLength - 7))) : 0;
    }
    float brake() const {
        return phase == Recover ? sinf(pi * release()) : 0;
    }
    float fall() const { return phase == Fall ? Motion::ease((age - 16) / 75.f) : 0; }
    float tuck() const { return phase == BreakAway ? sinf(pi * age / 42.f) : 0; }
    float tilt() const {
        float kick = reaction == Cut::Up ? .54f : reaction == Cut::Down ? -.38f : .31f * (-face * repel);
        return .047f * sinf(time * 4) + .026f * sinf(beat - .45f) + moveLean + .16f * coil() -
               (high ? .10f : .21f) * swing() + kick * stagger() - .72f * fall() + .19f * tuck() +
               .16f * sinf(2 * pi * release());
    }
    Point2 local(float dx, float dy, float angle) const {
        return {x - face * (dx * cosf(angle) - dy * sinf(angle)), y + dx * sinf(angle) + dy * cosf(angle)};
    }
    Point2 head() const { return local(-84, -9, tilt()); }
    Point2 hinge() const { return local(-44, 17, tilt()); }
    float hookAngle() const {
        return .32f + .094f * sinf(beat * .5f) - .42f * coil() + (high ? 1.29f : 1.07f) * swing() +
               .71f * fall() + .28f * tuck() + .39f * stagger();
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
    int hurt(int direction, Cut kind, bool aerial,int damage=1) {
        if (!alive() || tagged)
            return 0;
        inheritedCoil = coil();
        inheritedSwing = swing();
        tagged = true;
        perched = false;
        reaction = kind;
        airHit = aerial;
        repel = direction;
        combo = recent ? combo + 1 : 1;
        recent = 102;
        woundLength = kind == Cut::Up ? 37 : kind == Cut::Down ? 32 : 28;
        if (combo >= 2)
            woundLength = 15;
        else if (hp == 2)
            woundLength = 19;
        vx = direction * (kind == Cut::Across ? (aerial ? 760 : 655) : kind == Cut::Up ? 246 : 315);
        hp=hp>damage ? hp-damage : 0;
        enter(hp ? Wound : Fall);
        return !hp ? Fade : kind == Cut::Up ? Lift : kind == Cut::Down ? Crush : Crack;
    }
    void aim(const Motion &m, float range, bool answer = false) {
        samples = 0;
        returning = answer;
        perched = false;
        high = !answer && !m.grounded && m.y < base + 775 && m.vy < 350;
        lineY = high ? limit(m.y - 165, base + 468, base + 502) : base + 704;
        windup = answer ? 52 : (hp <= 2 ? 54 : 62) + (high ? 10 : 0);
        liftOff = answer ? y - base - 475 : fminf(y - base - 455, high ? 119 : hp <= 2 ? 146 : 85);
        setback = limit((answer ? 405 : 305) - range, 74, answer ? 315 : 215);
        float lead = limit(m.vx * face * .15f, -50, 65);
        distance = limit(range + setback - 150 + lead, 90, answer ? 570 : 457);
        // At a wall, use the actual room to retreat when computing the endpoint.
        float available = face == 1 ? x - left : right - x;
        distance = fmaxf(0, distance - fmaxf(0, setback - available));
        setback = fminf(setback, available);
        vx = 0;
        spent = false;
        enter(Coil);
    }
    void trail() {
        if (samples < 10)
            ++samples;
        for (int i = samples - 1; i > 0; --i)
            wake[i] = wake[i - 1];
        wake[0] = edge(2);
    }
    bool committed() const { return phase == Coil || phase == Dive; }
    bool resting() const { return phase == Hover || phase == Patrol; }
    int step(const Motion &m, bool clear = true) {
        if (phase == Gone || (resting() && !Encounter::visible(m, x, y, 450)))
            return 0;
        Point2 before{x, y};
        ++age;
        time += dt;
        float dx = m.x - x, range = fabsf(dx);
        if (m.mapW && (m.y < base + 315 || m.y > base + 1030 ||
                       !Encounter::present(m, before, Encounter::moth))) {
            range = 10000;
            clear = false;
        }
        int toward = dx > 0 ? 1 : -1;
        int cue = 0;
        if (recent)
            --recent;
        if (turn)
            --turn;
        float speed = phase == Notice      ? 25
                      : phase == Hunt      ? 17
                      : phase == Coil      ? 5
                      : phase == Dive      ? 22
                      : phase == Fall      ? 2
                      : phase == BreakAway ? 26
                      : phase == Recover   ? 6 + 9 * release()
                                           : 10;
        pulse = mix(pulse, speed, .18f);
        beat += dt * pulse;
        moveLean = mix(moveLean, phase == Hunt || phase == Patrol ? -.00029f * face * vx : 0, .12f);
        float bob = 12 * sinf(time * 3.5f) + 5 * cosf(beat - .7f);
        if (phase == Dive || phase == Recover) {
            if (phase == Recover && age > 10)
                samples = 0;
        } else
            samples = 0;
        if ((phase == Hover || phase == Patrol) && range < (dx * face >= 0 ? Encounter::moth.senses : 410)) {
            face = toward;
            unseen = 0;
            vx = 0;
            enter(Notice);
            cue = Call;
        }
        switch (phase) {
        case Hover:
            x += .40f * face * sinf(2 * pi * age / 108.f);
            y = approach(y, base + 610 + bob, 1.3f);
            if (age >= 108)
                enter(Patrol);
            break;
        case Patrol:
            vx = approach(vx, face * 158.f, 6);
            x += vx * dt;
            y = approach(y, base + 606 + bob, 1.6f);
            if ((x < origin - 540 && face < 0) || (x > origin + 540 && face > 0) || age >= 320) {
                face = x < origin - 540 ? 1 : x > origin + 540 ? -1 : -face;
                vx = 0;
                turn = 20;
                enter(Hover);
            }
            break;
        case Notice:
            y = startY - 38 * sinf(pi * age / 44.f);
            if (age >= 44)
                enter(Hunt);
            break;
        case Hunt: {
            unseen = range > Encounter::moth.territory ? unseen + 1 : 0;
            if (unseen > Encounter::moth.resetAfter) {
                face = x > origin - 90 ? -1 : 1;
                vx = 0;
                perched = false;
                unseen = 0;
                enter(Patrol);
                break;
            }
            // Hysteresis prevents repeated left/right flips directly above the player.
            if (face != toward && range > 42 && !turn) {
                face = toward;
                turn = 16;
                vx = 0;
            }
            float wanted = !clear && range < 470 ? limit((range - 408) * 4, -270, 230)
                           : hp <= 2             ? 467.f
                                                 : 417.f;
            vx = approach(vx, face * wanted, 13);
            x += vx * dt;
            y = approach(y, base + (perched ? 525 : 657) + bob, 2.2f);
            if (clear && age > 12 && range < 470 && (face == toward || range < 42)) {
                aim(m, range);
                cue = high ? High : Charge;
            }
            break;
        }
        case Coil:
            x = startX - face * setback * coil();
            y = startY - liftOff * coil() + 9 * sinf(2 * pi * age / windup);
            if (age >= windup) {
                enter(Dive);
                cue = Slice;
            }
            break;
        case Dive: {
            float t = progress(36);
            x = startX + face * distance * t;
            y = mix(startY, lineY, progress(25)) - 22 * sinf(pi * t);
            if (age >= Encounter::mothDiveDuration) {
                // A missed first pass at half health leaves enough time to dodge the reply.
                // Commit to one new line; a second miss always opens a punish window.
                if (!spent && hp <= 2 && !returning && range <= 570 && (!m.mapW || clear)) {
                    face = toward;
                    aim(m, range, true);
                    cue = Answer;
                    break;
                }
                recovery = returning ? 100 : spent ? 60 : 82;
                enter(Recover);
            }
            break;
        }
        case Recover: {
            // Glide past the apex, brake, then gather the wings before taking off.
            float t = release();
            x = startX + face * (26 * sinf(pi * progress(46)) - 39 * t);
            y = mix(startY, base + 651 + bob, Motion::ease((t - .34f) / .66f)) + 7 * sinf(pi * t);
            if (age >= recovery) {
                enter(Hunt);
                cue = Flutter;
            }
            break;
        }
        case Wound: {
            x += vx * dt;
            vx *= .92f;
            float arc = reaction == Cut::Up     ? -108
                        : reaction == Cut::Down ? limit(base + 728 - startY, 12, 109)
                        : airHit                ? -52
                                                : -31;
            y = mix(startY, base + 651, progress(woundLength)) + arc * stagger();
            y = fminf(base + 725, y);
            if (age >= woundLength) {
                vx = 0;
                if (combo >= 2 || hp == 1 || range < 120) {
                    repel = range > 1 ? -toward : -face;
                    escape = combo >= 2 || hp == 1 ? 494 : 222;
                    if (x + repel * escape < left || x + repel * escape > right)
                        repel = -repel;
                    combo = 0;
                    enter(BreakAway);
                    cue = Flutter;
                } else
                    enter(Hunt);
            }
            break;
        }
        case BreakAway:
            x = startX + repel * escape * progress(42);
            // Stay above repeated ground swings after breaking a rapid pair.
            perched = escape > 222;
            y = startY - (perched ? 214 * progress(25) : 108 * tuck());
            if (age >= 42)
                enter(Hunt);
            break;
        case Fall:
            x += vx * dt;
            vx *= .939f;
            y = mix(startY, base + 720, fall()) - 48 * sinf(pi * progress(54));
            if (age == 75)
                cue = Scatter;
            if (age >= 159)
                enter(Gone);
            break;
        case Gone:
            break;
        }
        x = limit(x, left, right);
        int contact = Encounter::fly(m, before, x, y, Encounter::moth);
        if (phase == Dive)
            trail();
        if (contact && committed()) {
            vx = 0;
            recovery = 94;
            enter(Recover);
            return Flutter;
        }
        if ((contact & Encounter::Wall) && phase == Patrol) {
            face = -face;
            vx = 0;
            enter(Hover);
        }
        return cue;
    }
};
