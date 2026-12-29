#pragma once
#include "motion.h"

// All timers use simulation ticks. HUD interpolation is independent of drawing frequency.
struct Vitality {
    static constexpr int slots = 8, initial = Abilities::baseHealth, cost = 2, duration = 84;
    static constexpr int capacity = Abilities::baseLume + Abilities::reserveBonus;
    enum Cue { Gather = 1 << 18, Mend = 1 << 19, Defeat = 1 << 20 };
    int maximum = initial, hp = initial, energy = cost, reserve = capacity;
    int channel = 0, bloom = 0, wound = 0, fallen = 0;
    bool released = true, quick = false;
    int healTicks() const { return quick ? 60 : duration; }
    bool alive() const { return hp > 0; }
    void reset(int count) {
        *this = Vitality{};
        hp = maximum = count;
    }
    void add(int amount) { energy = int(limit(energy + amount, 0, reserve)); }
    void tick() {
        if (wound)
            --wound;
        if (bloom)
            --bloom;
    }
    int hit() {
        if (!alive())
            return 0;
        --hp;
        channel = bloom = 0;
        wound = 46;
        released = false;
        return 32 | (hp == 0 ? Defeat : 0);
    }
    // Resolve only after collision so an impact on the final tick wins.
    int heal(const Input &in, Motion &m, bool busy) {
        if (!in.heal)
            released = true;
        bool ready = alive() && hp < maximum && energy >= cost && !busy && !m.struck && m.grounded &&
                     !m.stun && !m.wall && !m.burst && !m.kickAge && !m.takeoff && !m.dashBuffer &&
                     !m.buffer && !in.jump && !in.tap && !in.dash && fabsf(in.axis) < .01f && fabsf(m.vx) < 1;
        int cue = 0;
        if (!ready || !in.heal || !released) {
            channel = 0;
            if (in.heal)
                released = false;
        } else if (++channel == healTicks()) {
            ++hp;
            add(-cost);
            bloom = 54;
            channel = 0;
            released = false;
            cue = Mend;
        } else if (channel == 1)
            cue = Gather;
        m.focus = approach(m.focus, channel ? 1.f : 0.f, 1.f / (channel ? 26 : 17));
        return cue;
    }
};
