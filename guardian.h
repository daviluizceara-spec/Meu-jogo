#pragma once
#include "vespera.h"

struct Guardian {
    enum State { Arrival, Stalk, Tell, Strike, Rest, Fracture, Fall, Gone };
    enum Move { Rush, Reap, Vault, Spires };
    enum Cue { Toll = 1 << 26, Grind = 1 << 27, Impact = 1 << 28, Ignite = 1 << 29, Farewell = 1 << 30 };
    static constexpr int maximum = 16, intro = 372, change = 228, ending = 348;
    State state = Arrival;
    Move move = Rush;
    int hp = maximum, age = 0, face = -1, count = 0, windup = 0, active = 0, recovery = 0, recoil = 0,
        lag = 0;
    float x = 1930, y = 900, clock = 0, stride = 0, pace = 0, from = 0, dest = 0, lock = 0;
    float shown = maximum, loss = maximum;
    bool second = false, spent = false, tagged = false;
    bool alive() const { return hp > 0; }
    bool vulnerable() const { return state == Stalk || state == Tell || state == Strike || state == Rest; }
    bool locked() const { return state == Arrival || state == Fall || state == Gone; }
    float progress(int span) const { return Motion::ease(float(age) / span); }
    float reveal() const { return state == Arrival ? Motion::ease((age - 84) / 178.f) : 1; }
    float opening() const { return state == Fracture ? Motion::ease((age - 59) / 75.f) : second ? 1 : 0; }
    float dying() const { return state == Fall ? Motion::ease((age - 24) / 133.f) : state == Gone ? 1 : 0; }
    float fold() const { return 1 - reveal() + dying(); }
    float recoilPose() const { return sinf(pi * recoil / 22.f); }
    float charge() const {
        if (state == Tell)
            return Motion::ease(age / (windup * .78f));
        if (state == Strike)
            return 1 - progress(move == Vault ? 53 : move == Spires ? 16 : 13);
        return 0;
    }
    float force() const {
        if (state == Strike)
            return move == Vault ? Motion::ease((age - 43) / 27.f) : progress(move == Reap ? 20 : 13);
        if (state == Rest)
            return 1 - Motion::ease((age - 12) / (recovery * .77f));
        return 0;
    }
    float stagger() const { return state == Fracture ? sinf(pi * age / change) : 0; }
    float crouch() const {
        return 123 * fold() + 27 * recoilPose() + 38 * stagger() + charge() * (move == Vault ? 94 : 38) +
               force() * (move == Rush   ? 56
                          : move == Reap ? 68
                                         : 103);
    }
    float tilt() const {
        return .055f + .02f * sinf(clock * 2.9f) + .38f * fold() - .28f * stagger() - .13f * recoilPose() +
               charge() * (move == Vault ? .32f : -.16f) + force() * (move == Rush ? .39f : .28f);
    }
    Point2 local(float u, float v) const {
        float a = tilt();
        return {x + face * (u * cosf(a) - v * sinf(a)), y - 202 + crouch() + u * sinf(a) + v * cosf(a)};
    }
    Disc body(int j) const {
        if (j == 0)
            return {local(20, -264), 104};
        if (j == 1)
            return {local(0, -126), 151};
        return {{x, y - 105}, 122};
    }
    // Both the renderer and the collision solver use this weapon transform.
    struct Weapon {
        Point2 hand;
        float angle;
    };
    Weapon weapon() const {
        float u = charge(), w = force(), h = fold(), a = stagger();
        float X = 206, Y = -337 + 8 * sinf(clock * 3), angle = .74f;
        X = mix(X, move == Rush ? 98 : move == Reap ? 131 : 74, u);
        Y = mix(Y, move == Rush ? -175 : move == Reap ? -457 : -470, u);
        angle = mix(angle, move == Rush ? .05f : move == Reap ? -1.73f : -1.29f, u);
        X = mix(X, move == Rush ? 314 : move == Reap ? 248 : 225, w);
        Y = mix(Y, move == Rush ? -139 : move == Reap ? -168 : -296, w);
        angle = mix(angle, move == Rush ? .01f : move == Reap ? .22f : .78f, w);
        X = mix(X, 225, h);
        Y = mix(Y, -181, h);
        angle = mix(angle, .39f, h);
        return {{x + face * (X + 63 * a), y + Y - 102 * a}, angle - .55f * a};
    }
    Point2 edge(float reach) const {
        Weapon g = weapon();
        return {g.hand.x + face * reach * cosf(g.angle), g.hand.y + reach * sinf(g.angle)};
    }
    void enter(State next) {
        state = next;
        age = 0;
    }
    int hurt(int, Cut, bool) {
        if (!vulnerable() || tagged)
            return 0;
        tagged = true;
        recoil = 22;
        lag = 54;
        if (!--hp) {
            enter(Fall);
            return Farewell;
        }
        if (hp == maximum / 2) {
            enter(Fracture);
            return Ignite;
        }
        return 0;
    }
    void plan(const Motion &m) {
        float dx = m.x - x;
        if (fabsf(dx) > 8)
            face = dx > 0 ? 1 : -1;
        // Rotate through all four tells. Swap a close opening for a distant one.
        static constexpr Move first[] = {Rush, Reap, Vault, Spires};
        static constexpr Move enraged[] = {Spires, Vault, Reap, Rush};
        const int slot = count;
        count = (count + 1) % 4;
        move = second ? enraged[slot] : first[slot];
        if (move == Reap && fabsf(dx) > 737)
            move = Rush;
        if (move == Rush && fabsf(dx) < 260 && !second)
            move = Reap;
        const int times[] = {89, 92, 79, 122};
        const int lengths[] = {49, 46, 130, 74};
        windup = times[move] - (second ? 15 : 0);
        active = lengths[move];
        recovery = (move == Vault ? 108 : move == Spires ? 116 : 96) - (second ? 20 : 0);
        from = x;
        lock = m.x;
        dest = limit(move == Vault ? lock : from + face * limit(fabsf(dx) + 160, 505, 1310), 246, 2514);
        spent = false;
        enter(Tell);
    }
    float wave() const { return 120 + (age - 70) * (second ? 20.f : 16.f); }
    float spikeHeight() const { return 514 * progress(13) * (1 - Motion::ease((age - 38) / 30.f)); }
    // Emit explicit world-space capsules for the actual dangerous portion of each move.
    template <class F> void hazards(F emit) const {
        if (state != Strike)
            return;
        if (move == Reap && age >= 18 && age <= 33)
            emit(Blade{edge(-40), edge(393)}, 48);
        if (move == Rush && age >= 12 && age <= 44)
            emit(Blade{{x, y - 143}, edge(397)}, 42);
        if (move == Vault && age >= 70) {
            if (age <= 80)
                emit(Blade{{x - 138, 850}, {x + 138, 850}}, 51);
            for (int s = -1; s <= 1; s += 2)
                emit(Blade{{x + s * wave(), 847}, {x + s * wave(), 884}}, 44);
        }
        if (move == Spires && age >= 5 && age <= 55)
            for (int i = -2; i <= 2; i++) {
                float X = lock + 505 * i;
                emit(Blade{{X, 895}, {X, 930 - spikeHeight()}}, 44);
            }
    }
    int step(const Motion &m) {
        if (state == Gone)
            return 0;
        ++age;
        clock += dt;
        if (recoil)
            --recoil;
        shown = approach(shown, float(hp), .058f);
        if (lag)
            --lag;
        else
            loss = approach(loss, float(hp), .032f);
        float dx = m.x - x, d = fabsf(dx);
        int dir = dx < 0 ? -1 : 1;
        float old = x;
        int cue = 0;
        switch (state) {
        case Arrival:
            if (age == 12 || age == 174)
                cue = Toll;
            if (age >= intro)
                enter(Stalk);
            break;
        case Stalk:
            if (d > 65)
                face = dir;
            if (d > 352)
                x += face * (second ? 3.9f : 2.8f);
            if (age >= (second ? 32 : 50)) {
                plan(m);
                cue = move == Spires ? Toll : Grind;
            }
            break;
        case Tell:
            if (move == Rush)
                x = from - face * 64 * charge();
            if (age >= windup) {
                from = x;
                enter(Strike);
                cue = move == Vault ? Grind : Impact;
            }
            break;
        case Strike:
            if (move == Rush)
                x = mix(from, dest, Motion::ease((age - 5) / 39.f));
            if (move == Reap)
                x = from + face * 125 * progress(24);
            if (move == Vault) {
                float t = limit(age / 70.f, 0, 1);
                x = mix(from, dest, Motion::ease(t));
                y = 900 - 415 * 4 * t * (1 - t);
                if (age == 70)
                    cue = Impact;
            }
            if (age >= active)
                enter(Rest);
            break;
        case Rest:
            if (age >= recovery)
                enter(Stalk);
            break;
        case Fracture:
            y = approach(y, 900, 10);
            if (age == 97)
                cue = Impact;
            if (age >= change) {
                second = true;
                count = 0;
                enter(Stalk);
            }
            break;
        case Fall:
            y = approach(y, 900, 9);
            if (age == 122)
                cue = Toll;
            if (age >= ending)
                enter(Gone);
            break;
        case Gone:
            break;
        }
        x = limit(x, 246, 2514);
        pace = approach(pace, state == Stalk && d > 352 ? 1.f : 0.f, .07f);
        if (state == Stalk)
            stride += fabsf(x - old) * .019f;
        return cue;
    }
};
