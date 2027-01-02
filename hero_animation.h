#pragma once
#include "combat.h"
#include "ui_animation.h"
#include "animation_continuity.hpp"

namespace HeroAnimation {
enum State { Idle, Walk, Run, Stop, Takeoff, Rise, Apex, Fall, Brace, Land,
             GroundDash, AirDash, WallSlide, WallJump, Heal, Hurt, Death, Interact, Attack, HealEnd, Dodge, Charge, StateCount };
enum Event { PlantFront, PlantRear, Launch, Contact, Burst, Recoil, Mend, Touch, EventCount };

// Offsets in rig pixels and radians. Feet are relative to the existing physical rig targets.
struct Pose {
    enum Channel { HipX, HipY, Spine, Head, Sword, Mantle, Hem, Ribbon,
                   FrontX, FrontLift, FrontPitch, RearX, RearLift, RearPitch,
                   ShoulderX, ShoulderY, Elbow, Reach, Count };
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
        const int i = next - 1, j = next;
        const Key &a = keys[i], &b = keys[j];
        const float h = float(b.tick - a.tick), u = (tick - a.tick)/h;
        const bool periodic = clock == Loop || clock == Stride;
        const int prev = i > 0 ? i-1 : (periodic && count > 2 ? count-2 : i);
        const int later = j+1 < count ? j+1 : (periodic && count > 2 ? 1 : j);
        const float h0 = i > 0 ? float(a.tick-keys[prev].tick) :
                         (periodic ? float(keys[count-1].tick-keys[prev].tick) : 0.f);
        const float h1 = j+1 < count ? float(keys[later].tick-b.tick) :
                         (periodic ? float(keys[later].tick-keys[0].tick) : 0.f);
        Pose result;
        for (int k=0;k<Pose::Count;++k) {
            float d=(b.pose.p[k]-a.pose.p[k])/h;
            float ma=h0>0?TravessiaAnim::slope((a.pose.p[k]-keys[prev].pose.p[k])/h0,d,h0,h):0.f;
            float mb=h1>0?TravessiaAnim::slope(d,(keys[later].pose.p[k]-b.pose.p[k])/h1,h,h1):0.f;
            result.p[k]=TravessiaAnim::cubic(a.pose.p[k],b.pose.p[k],ma,mb,h,u);
        }
        return result;
    }
};
template<int N> constexpr Clip clip(const Key (&keys)[N], int blendTicks, Clip::Clock clock = Clip::Age) {
    return {keys, N, blendTicks, clock};
}

// Timings are simulation ticks. The reference frames are retargeted to the
// approved mask, feet and seven painted pieces instead of swapping silhouettes.
constexpr Pose body(Pose p, float shoulderX=0,float shoulderY=0,float elbow=0,float reach=0){
    p.p[Pose::ShoulderX]=shoulderX; p.p[Pose::ShoulderY]=shoulderY;
    p.p[Pose::Elbow]=elbow; p.p[Pose::Reach]=reach;
    return p;
}
constexpr Key idle[] = {
    {0,{}},
    {47,body({{0,-1,-.010f,.019f,-.017f,.013f,.006f,.024f}},0,-1,.031f)},
    {96,body({{0,-2,-.014f,.029f,.020f,.027f,.035f,.040f}},1,-1,.060f)},
    {141,body({{0,-1,-.009f,.017f,.025f,.010f,.027f,.028f}},0,-1,.047f)},
    {198,body({{0,1,.008f,-.009f,-.013f,-.012f,-.006f,-.033f}},-1,0,-.026f)},
    {249,body({{0,1,.011f,-.006f,-.015f,-.006f,-.025f,-.043f}},0,1,-.044f)},
    {300,{}}
};
constexpr Key walk[] = {
    {0,body({{-2,1,-.024f,.016f,.04f,0,-.02f,.018f}},1,0,.12f)},
    {23,body({{1,-2,.020f,-.013f,-.035f,.018f,.036f,-.010f,2,3,0,-2,3,0}},-1,-2,-.14f)},
    {49,body({{-2,1,-.017f,.011f,.026f,.006f,-.012f,.021f}},1,0,.12f)},
    {74,body({{2,-2,.022f,-.014f,-.041f,.019f,.031f,-.014f,-2,3,0,2,3,0}},-1,-2,-.14f)},
    {100,body({{-2,1,-.024f,.016f,.04f,0,-.02f,.018f}},1,0,.12f)}
};
constexpr Key run[] = {
    {0,body({{-4,4,.025f,-.013f,-.083f,-.045f,.029f,-.065f,6,0,-.06f,-7,7,-.15f}},2,-1,.14f)},
    {11,body({{3,6,.073f,-.027f,.082f,.021f,.132f,.085f,7,2,.08f,-10,11,-.17f}},-3,-3,.24f,.10f)},
    {24,body({{9,-4,.117f,-.052f,-.155f,-.082f,-.041f,-.096f,10,12,.11f,-5,4,-.13f}},2,-2,-.32f)},
    {37,body({{5,-2,.080f,-.044f,-.085f,-.058f,-.137f,-.16f,8,8,.13f,-4,2,0}},5,0,-.2f)},
    {50,body({{-4,4,.022f,-.014f,-.068f,-.029f,.022f,-.058f,-7,7,-.15f,6,0,-.06f}},2,-1,.15f)},
    {61,body({{4,6,.077f,-.017f,.078f,.026f,.116f,.079f,-10,11,-.17f,7,2,.08f}},-3,-3,.22f,.10f)},
    {74,body({{8,-4,.106f,-.042f,-.148f,-.075f,-.040f,-.101f,-5,4,-.13f,10,12,.11f}},2,-2,-.29f)},
    {87,body({{3,-2,.072f,-.04f,-.091f,-.049f,-.122f,-.142f,-4,2,0,8,8,.13f}},5,0,-.17f)},
    {100,body({{-4,4,.025f,-.013f,-.083f,-.045f,.029f,-.065f,6,0,-.06f,-7,7,-.15f}},2,-1,.14f)}
};
constexpr Key stop[] = {
    {0,body({{7,6,.10f,-.046f,-.06f,-.063f,.063f,.150f,12,0,.13f,-11,2,-.08f}},-2,0,-.21f)},
    {4,body({{-11,14,-.133f,.078f,.105f,.115f,.168f,.223f,13,0,.16f,-14,1,-.14f}},-3,4,.35f,.22f)},
    {10,body({{-9,9,-.114f,.063f,.150f,.074f,.097f,.161f,7,0,.07f,-7,3,.07f}},-2,2,.22f)},
    {17,body({{-3,3,-.047f,.031f,-.055f,-.068f,-.087f,-.066f}},1,0,-.09f)},
    {27,{}}
};
constexpr Key takeoff[] = {
    {0,body({{1,6,.075f,-.061f,-.092f,-.169f,-.170f,-.108f,4,2,0,-8,6,-.10f}},0,1,.17f)},
    {2,body({{8,-7,.065f,-.071f,-.155f,-.097f,-.092f,-.179f,12,21,.15f,-15,6,-.23f}},3,-5,-.29f,.16f)},
    {6,body({{5,-4,-.031f,-.044f,-.251f,-.017f,.007f,-.116f,14,26,.17f,-12,14,-.12f}},6,-3,-.40f,.18f)}
};
constexpr Key rise[] = {
    {0,body({{5,-4,-.031f,-.044f,-.251f,-.017f,.007f,-.116f,14,26,.17f,-12,14,-.12f}},6,-3,-.40f,.18f)},
    {12,body({{2,-1,-.062f,-.015f,-.111f,.098f,.137f,.077f,9,24,.09f,-18,11,-.12f}},4,-6,-.29f,.19f)},
    {25,body({{-4,4,-.040f,.035f,.013f,.143f,.204f,.166f,1,15,.016f,-10,20,.041f}},1,-3,.10f,.11f)},
    {43,body({{-6,5,-.048f,.049f,.089f,.060f,.161f,.181f,3,16,.06f,-8,16,-.11f}},-3,0,.16f)}
};
constexpr Key apex[] = {
    {0,body({{-6,5,-.048f,.049f,.089f,.060f,.161f,.181f,3,16,.06f,-8,16,-.11f}},-3,0,.16f)},
    {7,body({{-5,7,-.079f,.061f,.110f,.033f,.185f,.209f,5,17,.07f,-3,18,-.045f}},2,-5,.27f,.15f)},
    {17,body({{-4,4,-.066f,.070f,.141f,-.050f,.128f,.168f,7,3,-.02f,-6,10,.055f}},3,-4,.28f,.18f)}
};
constexpr Key fall[] = {
    {0,body({{-4,4,-.066f,.070f,.141f,-.050f,.128f,.168f,7,3,-.02f,-6,10,.055f}},3,-4,.28f,.18f)},
    {10,body({{-4,0,-.107f,.088f,.213f,-.123f,-.021f,-.052f,9,-1,-.12f,-9,4,.07f}},3,-3,.23f,.22f)},
    {23,body({{-3,-2,-.081f,.072f,.251f,-.115f,-.178f,-.151f,8,-3,-.16f,-7,0,.08f}},4,-6,.31f,.21f)},
    {41,body({{1,2,-.004f,.052f,.161f,-.105f,-.148f,-.157f,10,0,-.14f,-10,4,.05f}},4,-3,.16f,.13f)}
};
constexpr Key brace[] = {
    {0,body({{1,2,-.004f,.052f,.161f,-.105f,-.148f,-.157f,10,0,-.14f,-10,4,.05f}},4,-3,.16f,.13f)},
    {5,body({{6,9,.106f,.052f,-.050f,-.142f,-.139f,-.092f,10,0,-.13f,-9,1,.09f}},0,2,.34f,.26f)}
};
constexpr Key land[] = {
    {0,body({{6,8,.096f,.010f,-.069f,-.124f,-.106f,-.142f}},1,2,.23f,.13f)},
    {4,body({{8,18,.152f,-.012f,.014f,.016f,.102f,.077f}},-4,4,.43f,.32f)},
    {9,body({{4,11,.092f,.008f,-.032f,.124f,.182f,.196f}},-2,3,.28f,.15f)},
    {16,body({{1,2,-.018f,-.017f,.070f,.049f,.091f,.117f}},1,0,-.079f)},
    {25,{}}
};
constexpr Key groundDash[] = {
    {0,body({{-5,10,.026f,-.061f,.05f,.02f,.03f,.13f}},-3,4,.32f,.15f)},
    {4,body({{15,10,.187f,-.124f,-.201f,-.140f,-.208f,-.268f,10,4,.09f,-19,11,-.22f}},3,-4,-.5f)},
    {9,body({{17,8,.166f,-.141f,-.121f,-.112f,-.245f,-.292f,13,1,.05f,-21,13,-.22f}},5,0,-.38f)},
    {14,body({{8,5,.079f,-.075f,-.020f,-.055f,-.097f,-.158f,7,1,.09f,-9,6,-.08f}},2,2,.11f)},
    {19,body({{-4,7,-.088f,.050f,.113f,.136f,.152f,.167f}},-1,2,.37f)}
};
constexpr Key airDash[] = {
    {0,body({{5,5,.087f,-.086f,-.085f,-.055f,-.097f,-.121f,15,12,.15f,-13,5,-.14f}},2,-3,-.18f)},
    {4,body({{14,-1,.169f,-.140f,-.161f,-.129f,-.211f,-.271f,15,26,.2f,-20,10,-.18f}},6,-4,-.44f)},
    {10,body({{12,2,.138f,-.106f,-.092f,-.042f,-.168f,-.224f,9,27,.16f,-17,17,-.17f}},4,-2,-.35f)},
    {15,body({{5,3,.035f,-.04f,-.007f,.045f,-.066f,-.107f,6,13,.061f,-11,8,-.091f}},1,1,.02f)},
    {19,body({{-3,2,-.065f,.041f,.07f,.024f,-.026f,-.035f,3,4,.03f,-4,5,-.04f}},0,1,.24f)}
};
constexpr Key wallSlide[] = {
    {0,body({{-8,3,.053f,-.094f,.101f,.021f,-.111f,-.145f,12,10,.045f,-4,13,-.13f}},7,-3,.37f,.34f)},
    {17,body({{-11,5,.065f,-.081f,.136f,-.069f,-.076f,-.111f,13,14,.09f,-6,8,-.11f}},6,-5,.49f,.35f)},
    {33,body({{-10,7,.051f,-.059f,.127f,-.028f,-.029f,-.167f,14,9,.049f,-5,13,-.057f}},7,-3,.34f,.40f)},
    {51,body({{-9,5,.037f,-.066f,.093f,.037f,-.083f,-.180f,12,6,.012f,-8,16,-.09f}},5,-1,.29f,.36f)},
    {68,body({{-8,3,.053f,-.094f,.101f,.021f,-.111f,-.145f,12,10,.045f,-4,13,-.13f}},7,-3,.37f,.34f)}
};
constexpr Key wallJump[] = {
    {0,body({{2,9,.118f,-.037f,-.075f,-.043f,-.123f,-.078f,18,12,.195f,-20,0,-.26f}},1,1,.20f,.30f)},
    {4,body({{11,-3,.163f,-.087f,-.211f,-.103f,-.166f,-.211f,18,27,.218f,-20,2,-.29f}},4,-5,-.48f,.32f)},
    {10,body({{8,0,.075f,-.036f,-.132f,-.006f,-.115f,-.156f,12,23,.123f,-14,9,-.21f}},0,-5,-.31f,.26f)},
    {19,body({{3,4,-.039f,.019f,-.012f,.111f,.109f,.079f,6,18,.09f,-7,17,-.071f}},3,-2,.11f,.13f)},
    {30,body({{-2,3,-.050f,.027f,.084f,.075f,.139f,.158f,4,10,.04f,-8,12,-.031f}},3,0,.23f)}
};
constexpr Key heal[] = {
    {0,{}},
    {10,body({{-2,4,.081f,.066f,.078f,-.038f,-.094f,-.131f}},4,2,.18f,.22f)},
    {24,body({{-3,5,.108f,.083f,.062f,.013f,-.045f,-.069f}},-1,-4,.46f,.59f)},
    {42,body({{-5,8,.130f,.091f,-.134f,.054f,.080f,.091f}},-3,-6,.54f,.67f)},
    {62,body({{-4,6,.085f,.066f,-.122f,.097f,.142f,.154f}},-3,-8,.69f,.73f)},
    {78,body({{0,0,-.019f,-.042f,.032f,.124f,.165f,.154f}},0,-7,.71f,.72f)}
};
constexpr Key healEnd[] = {
    {0,body({{0,0,-.019f,-.042f,.032f,.124f,.165f,.154f}},0,-7,.71f,.72f)},
    {6,body({{1,-3,-.057f,-.051f,.049f,.077f,.204f,.219f}},2,-5,.39f,.44f)},
    {13,body({{1,1,-.001f,.019f,-.035f,-.043f,-.018f,.031f}},1,-1,.11f,.12f)},
    {22,{}}
};
constexpr Key hurt[] = {
    {0,body({{-8,1,-.157f,.063f,-.176f,.061f,.109f,.140f,-7,5,-.11f,5,1,.07f}},-3,-1,-.23f)},
    {3,body({{-15,6,-.205f,.103f,-.219f,.128f,.184f,.229f,-11,13,-.19f,8,6,.17f}},-4,3,-.52f,.48f)},
    {9,body({{-11,11,-.138f,.069f,-.109f,.033f,.147f,.225f,-8,8,-.11f,8,9,.12f}},-3,2,.22f,.35f)},
    {17,body({{-3,4,.045f,-.042f,.066f,-.050f,-.036f,.089f}},1,0,.30f,.14f)},
    {26,{}}
};
constexpr Key death[] = {
    {0,body({{-6,6,-.127f,.051f,-.093f,.08f,.093f,.111f}},-1,0,-.26f,.17f)},
    {8,body({{-13,11,-.179f,.088f,-.185f,.101f,.188f,.224f}},1,1,-.35f,.38f)},
    {20,body({{-12,20,.105f,.081f,-.086f,.051f,.107f,.165f,-14,4,-.10f,-20,5,-.18f}},0,3,.37f,.45f)},
    {35,body({{-11,26,.377f,.067f,-.175f,-.169f,-.143f,-.064f,-19,2,-.06f,-27,4,-.08f}},3,0,.53f,.37f)},
    {49,body({{-9,26,.474f,.205f,-.227f,-.197f,-.221f,-.169f,-24,3,-.021f,-45,3,-.067f}},5,1,.41f,.27f)},
    {70,body({{-10,26,.510f,.246f,-.234f,-.171f,-.202f,-.209f,-23,2,-.015f,-44,2,-.056f}},3,1,.40f,.25f)},
    {104,body({{-10,26,.510f,.246f,-.234f,-.174f,-.207f,-.226f,-23,2,-.015f,-44,2,-.056f}},3,1,.40f,.25f)}
};
constexpr Key interact[] = {
    {0,{}},
    {5,body({{-3,4,-.024f,.058f,.119f,.025f,-.026f,-.041f}},-1,2,.25f,.19f)},
    {12,body({{5,7,.077f,.079f,.092f,-.069f,-.061f,-.129f}},1,-2,.47f,.60f), Touch},
    {22,body({{5,4,.034f,.063f,.076f,-.026f,.062f,.039f}},0,-1,.28f,.37f)},
    {33,body({{-1,2,-.005f,.037f,-.027f,.019f,.060f,.081f}},1,0,.11f,.12f)},
    {44,{}}
};
// Lower the guard through the evasive step, then recover the feet before the cloak.
constexpr Key dodge[] = {
    {0,body({{-8,10,-.083f,.051f,.087f,.02f,.062f,.111f}},-3,3,.24f)},
    {5,body({{3,20,.130f,-.067f,-.185f,-.119f,-.120f,-.09f,10,6,.11f,-13,6,-.16f}},1,1,.52f,.31f)},
    {12,body({{12,28,.399f,-.151f,-.31f,-.208f,-.231f,-.232f,16,9,.18f,-19,9,-.16f}},5,-3,.55f,.43f)},
    {22,body({{7,22,.257f,-.099f,-.20f,-.114f,-.153f,-.195f,10,4,.09f,-13,8,-.15f}},4,-2,.39f,.24f)},
    {31,body({{-3,9,.066f,.025f,.044f,.113f,.149f,.155f}},0,1,.21f)},
    {45,{}}
};
constexpr Key charge[] = {
    {0,{}},
    {10,body({{-5,6,-.083f,.038f,-.049f,-.068f,-.06f,-.074f}},-6,7,.24f,.27f)},
    {26,body({{-10,11,-.139f,.061f,-.132f,-.095f,-.133f,-.154f,3,2,.01f,3,1,.021f}},-10,9,.34f,.41f)}
};
constexpr Clip clips[] = {
    clip(idle,10,Clip::Loop), clip(walk,8,Clip::Stride), clip(run,8,Clip::Stride), clip(stop,5),
    clip(takeoff,3), clip(rise,6), clip(apex,8), clip(fall,9), clip(brace,4), clip(land,4),
    clip(groundDash,3), clip(airDash,3), clip(wallSlide,6,Clip::Loop), clip(wallJump,3),
    clip(heal,7,Clip::Channel), clip(hurt,3), clip(death,4), clip(interact,6), clip(idle,0),
    clip(healEnd,4), clip(dodge,0), clip(charge,3)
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
        if (c.evading()) return Dodge;
        if (c.action.kind != Cut::None) return Attack;
        if (c.life.channel) return Heal;
        if (m.burst) return m.airDash ? AirDash : GroundDash;
        if (m.kickAge) return WallJump;
        if (m.wall) return WallSlide;
        if (m.grounded && c.chargeTicks >= 27) return Charge;
        if (!m.grounded) {
            if (m.takeoff) return Takeoff;
            if (m.vy < -240) return Rise;
            if (m.vy <= 240) return Apex;
            return m.brace > .23f ? Brace : Fall;
        }
        float speed = fabsf(m.vx);
        if (m.landings != landings || (state == Land && age < (speed > 430 ? 9 : 25)*m.landRecovery))
            return Land;
        if(c.life.bloom>=32 && speed<30 && fabsf(in.axis)<.12f) return HealEnd;
        if (weave && speed < 30 && fabsf(in.axis) < .12f)
            return Interact;
        bool braking=fabsf(in.axis)<.12f || in.axis*m.vx < -72;
        if(braking && ((state==Stop && age<24)||state==Run||state==Walk))
            return Stop;
        if(speed>(state==Run?420:460)) return Run;
        return speed > 28 ? Walk : Idle;
    }
    void advance(const Motion &m, const Combat &c, Input in, bool used,bool dialogue=false) {
        if (site != m.site || m.time < clock) {
            *this = {};
            site = m.site;
        }
        if(m.time==clock && !dialogue) return;
        clock=m.time;
        if(used) weave=interact[sizeof interact/sizeof *interact-1].tick+2;
        if (weave) --weave;
        auto next = choose(m,c,in);
        if (next != state) {
            from = pose;
            state = next;
            age = loopTick = 0;
        } else {
            if (age < 30000) ++age;
            if (loopTick < 30000) ++loopTick;
        }
        if(state==Death && m.grounded && m.landings!=landings && age>20)age=20;
        for (int i = 0; i < 2; ++i) {
            if (m.feet[i].planted && !wasPlanted[i])
                ++serial[PlantFront + i];
            wasPlanted[i] = m.feet[i].planted;
        }
        if (m.launches > launches) ++serial[Launch];
        if (m.landings > landings) ++serial[Contact];
        if (m.burst && !wasBurst) ++serial[Burst];
        if (m.stun && !wasStunned) ++serial[Recoil];
        if(c.life.bloom==54 && !dialogue) ++serial[Mend];
        launches = m.launches;
        landings = m.landings;
        wasBurst = m.burst != 0;
        wasStunned = m.stun != 0;

        const auto &cues = clips[state];
        const int end = cues.keys[cues.count - 1].tick;
        float sample=state==Death && !m.grounded?float(age<19?age:19):float(age);
        switch (cues.clock) {
        case Clip::Age: break;
        case Clip::Loop:
            if (loopTick >= end) loopTick = 0;
            sample = loopTick;
            break;
        case Clip::Stride: sample = m.phase * end; break;
        case Clip::Channel: sample = end * float(c.life.channel) / c.life.healTicks(); break;
        }
        if (state == Dodge) sample = 45.f*c.dodgeAge/Attacks::dodgeLength;
        if (state == Attack) {
            // Preserve the physical blade path and attack timing. Only cloth/head are authored here.
            const auto &cut=c.action;
            const float w=cut.weight(), travel=cut.sweep();
            const float sign=cut.kind==Cut::Up?-.85f:cut.kind==Cut::Down?1.1f:1.f;
            Pose attackVisual{};
            attackVisual[Pose::Head]=.020f*sign*w*sinf(pi*travel);
            const Pose::Channel cloth[]={Pose::Mantle,Pose::Hem,Pose::Ribbon};
            const float goals[]={.065f*sign*w*sinf(pi*travel),
                                .12f*sign*w*sinf(pi*travel-.36f),
                                .19f*sign*w*sinf(pi*travel-.72f)};
            const float stiffness[]={36.f,26.f,20.f};
            for (int k=0;k<3;++k) {
                Motion::spring(cape[k],capeVelocity[k],goals[k],stiffness[k]);
                attackVisual[cloth[k]]=limit(cape[k],-.31f,.31f);
            }
            pose=Pose::blend(from,attackVisual,UiAnim::reveal(age+1,9));
            return;
        }
        for(int k=0;k<3;++k)Motion::spring(cape[k],capeVelocity[k],0,24);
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
