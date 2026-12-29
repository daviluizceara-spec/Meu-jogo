#pragma once
#include "combat.h"
#include "ui_animation.h"

namespace HeroAnimation {
enum State { Idle, Walk, Run, Stop, Takeoff, Rise, Apex, Fall, Brace, Land,
             GroundDash, AirDash, WallSlide, WallJump, Heal, Hurt, Death, Interact, Attack, StateCount };
enum Event { PlantFront, PlantRear, Launch, Contact, Burst, Recoil, Mend, Touch, EventCount };

// Offsets in rig pixels and radians. Feet are relative to the existing physical rig targets.
struct Pose {
    enum Channel { HipX, HipY, Spine, Head, Sword, Mantle, Hem, Ribbon,
                   FrontX, FrontLift, FrontPitch, RearX, RearLift, RearPitch, Count };
    float p[Count]{};
    float operator[](Channel channel) const { return p[channel]; }
    float &operator[](Channel channel) { return p[channel]; }
    static Pose blend(const Pose &a, const Pose &b, float t) {
        Pose result;
        for (int i = 0; i < Count; ++i)
            result.p[i] = mix(a.p[i], b.p[i], t);
        return result;
    }
};
struct Key {
    int tick;
    Pose pose;
    int event = -1;
};
struct Clip {
    const Key *keys;
    int count, blendTicks;
    enum Clock { Age, Loop, Stride, Channel } clock;
    Pose sample(float tick) const {
        int next = 1;
        while (next < count && tick >= keys[next].tick)
            ++next;
        if (next == count)
            return keys[count - 1].pose;
        const Key &a = keys[next - 1], &b = keys[next];
        return Pose::blend(a.pose, b.pose, Motion::ease((tick - a.tick) / (b.tick - a.tick)));
    }
};
template<int N> constexpr Clip clip(const Key (&keys)[N], int blendTicks, Clip::Clock clock = Clip::Age) {
    return {keys, N, blendTicks, clock};
}

// The torso pivots above the ankles. Distinct keys carry the weight through each action.
// Airborne leg offsets are gated on contact in the renderer. The head artwork is rigid.
constexpr Key idle[] = {
    {0, {}}, {74, {{0,-1,0,-.008f,.013f,-.013f,-.008f,.015f}}},
    {153, {{0,1,.006f,.003f,-.008f,.010f,.020f,-.013f}}}, {225, {{0,0,0,.004f,0,0,-.007f,.009f}}}, {300, {}}
};
constexpr Key walk[] = {
    {0, {{-2,1,-.024f,.016f,.04f,0,-.02f,.018f}}},
    {23, {{1,-2,.020f,-.013f,-.035f,.018f,.036f,-.010f,2,3,0,-2,3,0}}},
    {49, {{-2,1,-.017f,.011f,.026f,.006f,-.012f,.021f}}},
    {74, {{2,-2,.022f,-.014f,-.041f,.019f,.031f,-.014f,-2,3,0,2,3,0}}},
    {100, {{-2,1,-.024f,.016f,.04f,0,-.02f,.018f}}}
};
constexpr Key run[] = {
    {0, {{-4,4,-.044f,.023f,.035f,.037f,-.025f,-.045f,2,0,0,-5,6,-.08f}}},
    {20, {{6,-3,.034f,-.026f,-.055f,.018f,.055f,.042f,6,10,.07f,-4,3,-.09f}}},
    {48, {{-4,3,-.033f,.022f,.043f,.032f,-.020f,-.025f,-5,6,-.08f,2,0,0}}},
    {70, {{7,-4,.037f,-.028f,-.057f,.014f,.059f,.058f,-4,3,-.09f,6,10,.07f}}},
    {100, {{-4,4,-.044f,.023f,.035f,.037f,-.025f,-.045f,2,0,0,-5,6,-.08f}}}
};
constexpr Key stop[] = {
    {0, {{4,3,.029f,-.021f,.026f,.062f,.084f,.147f}}},
    {6, {{-6,5,-.062f,.019f,.059f,-.005f,.039f,.108f}}},
    {15, {{-2,1,-.023f,.012f,-.018f,-.029f,-.067f,-.023f}}}, {29, {}}
};
constexpr Key takeoff[] = {
    {0, {{2,3,.046f,-.033f,-.040f,-.080f,-.101f,-.081f,4,6,0,-9,5,-.10f}}},
    {4, {{7,-5,.010f,-.057f,-.090f,-.061f,-.082f,-.158f,11,18,.13f,-13,8,-.15f}}},
    {8, {{5,-2,-.035f,-.038f,-.090f,.015f,-.047f,-.108f,12,16,.16f,-9,9,-.14f}}}
};
constexpr Key rise[] = {
    {0, {{5,-2,-.035f,-.038f,-.090f,.015f,-.047f,-.108f,12,16,.16f,-9,9,-.14f}}},
    {13, {{1,2,-.053f,-.010f,-.039f,.065f,.102f,.044f,4,14,.09f,-15,8,-.06f}}},
    {29, {{-2,2,-.028f,.014f,.043f,.095f,.109f,.112f,-2,8,.02f,-8,12,0}}}
};
constexpr Key apex[] = {
    {0, {{-2,2,-.028f,.014f,.043f,.095f,.109f,.112f,-2,8,.02f,-8,12,0}}},
    {10, {{-5,5,-.055f,.025f,.077f,.044f,.131f,.157f,3,12,.08f,-5,13,-.08f}}},
    {19, {{-4,4,-.038f,.038f,.067f,-.033f,.106f,.129f,4,5,.04f,-3,9,-.04f}}}
};
constexpr Key fall[] = {
    {0, {{-4,4,-.038f,.038f,.067f,-.033f,.106f,.129f,4,5,.04f,-3,9,-.04f}}},
    {13, {{-3,-1,-.054f,.064f,.108f,-.094f,-.079f,.014f,8,1,-.08f,-8,3,.04f}}},
    {31, {{-2,1,-.054f,.041f,.082f,-.054f,-.101f,-.128f,7,2,-.07f,-6,4,.06f}}}
};
constexpr Key brace[] = {
    {0, {{-2,1,-.054f,.041f,.082f,-.054f,-.101f,-.128f,7,2,-.07f,-6,4,.06f}}},
    {6, {{5,4,.055f,.052f,.030f,-.026f,-.102f,-.139f,9,0,-.13f,-9,1,.09f}}}
};
constexpr Key land[] = {
    {0, {{4,4,.052f,.049f,.029f,-.026f,-.091f,-.133f}}},
    {5, {{4,11,.081f,.013f,-.075f,.104f,.131f,.013f}}},
    {12, {{1,4,.021f,-.033f,-.017f,.095f,.175f,.153f}}},
    {20, {{0,-2,-.012f,-.009f,.026f,-.023f,.037f,.104f}}}, {29, {}}
};
constexpr Key groundDash[] = {
    {0, {{2,6,.09f,-.082f,-.11f,-.06f,-.07f,-.08f}}},
    {5, {{12,6,.17f,-.114f,-.21f,-.13f,-.16f,-.23f,6,3,.07f,-12,6,-.16f}}},
    {12, {{7,3,.104f,-.082f,-.13f,-.03f,-.105f,-.176f,3,5,.10f,-7,5,-.12f}}},
    {19, {{-2,4,-.05f,.028f,.04f,.07f,.04f,-.04f}}}
};
constexpr Key airDash[] = {
    {0, {{3,4,.10f,-.080f,-.12f,-.04f,-.11f,-.09f,8,9,.04f,-13,5,-.14f}}},
    {5, {{10,0,.15f,-.105f,-.20f,-.11f,-.19f,-.26f,13,16,.14f,-15,12,-.16f}}},
    {12, {{7,1,.08f,-.065f,-.12f,-.01f,-.14f,-.184f,9,14,.10f,-8,15,-.12f}}},
    {19, {{-3,2,-.035f,.036f,.04f,.037f,-.041f,-.051f,1,6,.04f,-3,4,-.06f}}}
};
constexpr Key wallSlide[] = {
    {0, {{-8,2,.033f,-.071f,.090f,.028f,-.079f,-.119f,7,8,.03f,-4,8,-.10f}}},
    {22, {{-10,4,.061f,-.055f,.115f,-.033f,-.041f,-.091f,8,11,.07f,-6,6,-.12f}}},
    {49, {{-9,3,.049f,-.063f,.106f,-.011f,-.063f,-.148f,7,7,.045f,-5,10,-.11f}}},
    {74, {{-8,2,.033f,-.071f,.090f,.028f,-.079f,-.119f,7,8,.03f,-4,8,-.10f}}}
};
constexpr Key wallJump[] = {
    {0, {{-1,4,.081f,-.044f,-.090f,-.04f,-.079f,-.082f,14,11,.14f,-17,2,-.22f}}},
    {5, {{8,-3,.118f,-.068f,-.16f,-.07f,-.15f,-.185f,16,21,.16f,-16,4,-.26f}}},
    {13, {{5,2,.055f,-.010f,-.11f,.02f,-.049f,-.149f,6,18,.08f,-10,10,-.12f}}},
    {27, {{0,1,-.029f,.013f,.03f,.070f,.093f,.061f,3,13,.04f,-5,9,-.04f}}}
};
constexpr Key heal[] = {
    {0, {}}, {19, {{-2,3,.049f,.045f,-.113f,-.048f,-.060f,-.083f}}},
    {54, {{-3,7,.061f,.066f,-.128f,.020f,.053f,.047f}}},
    {78, {{1,0,-.025f,-.057f,.053f,.088f,.073f,.106f}}}
};
constexpr Key hurt[] = {
    {0, {{-6,1,-.115f,.047f,-.157f,.058f,.095f,.079f,-3,3,-.06f,4,1,.07f}}},
    {4, {{-12,5,-.166f,.079f,-.197f,.116f,.145f,.116f,-6,9,-.11f,6,4,.12f}}},
    {11, {{-7,8,-.081f,.057f,-.101f,.080f,.161f,.187f,-3,7,-.09f,4,6,.10f}}},
    {20, {{-1,3,.019f,-.028f,.041f,-.048f,-.039f,.006f}}}, {27, {}}
};
constexpr Key death[] = {
    {0, {{-6,2,-.105f,.05f,-.08f,.05f,.08f,.10f}}},
    {9, {{-8,6,-.156f,.069f,-.140f,.096f,.142f,.154f}}},
    {27, {{-4,11,.083f,.018f,-.051f,.036f,.111f,.125f}}},
    {43, {{-5,14,.153f,.061f,-.037f,-.085f,-.043f,-.059f}}},
    {64, {{-6,10,.104f,.047f,-.043f,-.048f,-.084f,-.121f}}},
    {98, {{-6,10,.101f,.049f,-.040f,-.046f,-.082f,-.110f}}}
};
constexpr Key interact[] = {
    {0, {}}, {8, {{4,1,.043f,-.011f,-.117f,-.035f,-.022f,-.044f}}, Touch},
    {17, {{2,4,.043f,.033f,-.091f,.018f,.035f,.021f}}},
    {30, {{-1,1,-.017f,.005f,.031f,.007f,.039f,.064f}}}, {43, {}}
};
constexpr Clip clips[] = {
    clip(idle,10,Clip::Loop), clip(walk,8,Clip::Stride), clip(run,8,Clip::Stride), clip(stop,5),
    clip(takeoff,3), clip(rise,6), clip(apex,8), clip(fall,9), clip(brace,4), clip(land,4),
    clip(groundDash,3), clip(airDash,3), clip(wallSlide,6,Clip::Loop), clip(wallJump,3),
    clip(heal,7,Clip::Channel), clip(hurt,3), clip(death,4), clip(interact,6), clip(idle,0)
};
static_assert(sizeof(clips) / sizeof(*clips) == StateCount, "Each hero state needs a clip");

struct Player {
    State state = Idle;
    Pose pose{}, from{};
    int age = 0, loopTick = 0, weave = 0;
    int site = -2, launches = 0, landings = 0;
    float clock = -1;
    bool wasPlanted[2]{};
    bool wasBurst = false, wasStunned = false;
    unsigned serial[EventCount]{};
    float cape[3]{}, capeVelocity[3]{};

    State choose(const Motion &m, const Combat &c, Input in) const {
        if (!c.life.alive()) return Death;
        if (m.stun) return Hurt;
        if (c.action.kind != Cut::None) return Attack;
        if (c.life.channel) return Heal;
        if (m.burst) return m.airDash ? AirDash : GroundDash;
        if (m.kickAge) return WallJump;
        if (m.wall) return WallSlide;
        if (!m.grounded) {
            if (m.takeoff) return Takeoff;
            if (m.vy < -240) return Rise;
            if (m.vy <= 240) return Apex;
            return m.brace > .23f ? Brace : Fall;
        }
        float speed = fabsf(m.vx);
        if (m.landings != landings || (state == Land && age < (speed > 430 ? 9 : 25)))
            return Land;
        if (weave && speed < 30 && fabsf(in.axis) < .12f)
            return Interact;
        if (speed > (state == Run ? 420 : 460))
            return Run;
        if (fabsf(in.axis) < .12f && ((state == Stop && age < 24) || state == Run || state == Walk))
            return Stop;
        return speed > 28 ? Walk : Idle;
    }
    void advance(const Motion &m, const Combat &c, Input in, bool used) {
        if (site != m.site || m.time < clock) {
            *this = {};
            site = m.site;
        }
        if (m.time == clock) return;
        clock = m.time;
        if (used) weave = clips[Interact].keys[4].tick + 1;
        if (weave) --weave;
        auto next = choose(m,c,in);
        if (next != state) {
            from = state == Attack ? Pose{} : pose;
            state = next;
            age = loopTick = 0;
        } else {
            if (age < 30000) ++age;
            if (loopTick < 30000) ++loopTick;
        }
        for (int i = 0; i < 2; ++i) {
            if (m.feet[i].planted && !wasPlanted[i])
                ++serial[PlantFront + i];
            wasPlanted[i] = m.feet[i].planted;
        }
        if (m.launches > launches) ++serial[Launch];
        if (m.landings > landings) ++serial[Contact];
        if (m.burst && !wasBurst) ++serial[Burst];
        if (m.stun && !wasStunned) ++serial[Recoil];
        if (c.life.bloom == 54) ++serial[Mend];
        launches = m.launches;
        landings = m.landings;
        wasBurst = m.burst != 0;
        wasStunned = m.stun != 0;

        const auto &cues = clips[state];
        const int end = cues.keys[cues.count - 1].tick;
        float sample = age;
        switch (cues.clock) {
        case Clip::Age: break;
        case Clip::Loop:
            if (loopTick >= end) loopTick = 0;
            sample = loopTick;
            break;
        case Clip::Stride: sample = m.phase * end; break;
        case Clip::Channel: sample = end * float(c.life.channel) / c.life.healTicks(); break;
        }
        if (state == Attack) {
            pose = {};
            return;
        }
        if (sample <= end && cues.clock == Clip::Age)
            for (int i = 0; i < cues.count; ++i)
                if (cues.keys[i].event >= 0 && cues.keys[i].tick == age)
                    ++serial[cues.keys[i].event];
        float blend = cues.blendTicks ? UiAnim::reveal(age + 1, cues.blendTicks) : 1;
        pose = Pose::blend(from, cues.sample(sample), blend);
        const float force = m.grounded ? .66f + .34f * m.force : 1.f;
        if (state == Land) {
            pose[Pose::HipY] *= force;
            pose[Pose::Spine] *= force;
        }
        // Fixed-step damped followers. Short cloth reacts first, ribbon settles last.
        const Pose::Channel layers[] = {Pose::Mantle, Pose::Hem, Pose::Ribbon};
        constexpr float stiffness[] = {36, 26, 20};
        for (int i = 0; i < 3; ++i) {
            Motion::spring(cape[i], capeVelocity[i], pose[layers[i]], stiffness[i]);
            pose[layers[i]] = limit(cape[i], -.31f, .31f);
        }
    }
};
}
