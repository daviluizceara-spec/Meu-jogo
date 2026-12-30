#pragma once
#include "vespera.h"

namespace Attacks {
enum Style { Standing, Moving, Aerial, Rising, Plunge, Low, Return, Finish, AirReturn, Charged, Counter, Styles };
struct Timing {
    int first, last, chain, length, sound, trail, stopPercent, cancel;
};
// Simulation ticks at 120 Hz. The first and last contact ticks are inclusive.
constexpr Timing timing[Styles] = {
    {5,17,26,37,4,8,100,20}, {5,17,26,36,4,8,100,20}, {5,17,24,35,4,8,112,19},
    {5,17,28,37,4,8,130,20}, {5,17,29,38,4,8,155,22}, {5,17,28,37,4,8,100,20},
    {6,17,24,34,5,9,111,21}, {9,21,35,46,8,11,142,27},
    {6,17,26,36,5,8,123,21}, {10,26,39,51,9,12,173,32}, {5,18,29,40,4,10,157,22}
};
constexpr bool validTiming() {
    for (const auto &t : timing)
        if (!(0 < t.sound && t.sound < t.first && t.first <= t.last &&
              t.last < t.cancel && t.cancel <= t.chain && t.chain < t.length))
            return false;
    return true;
}
static_assert(validTiming(), "Attack windows must stay chronological");
constexpr int chargeHold = 61, comboGrace = 12;
constexpr int dodgeLength = 23, dodgeCooldown = 39, evadeFirst = 3, evadeLast = 13, perfectLast = 6;
constexpr int riposteWindow = 38;
constexpr int inputWindow = 17, lethalStopPercent = 215, shakeTicks = 13, duelRecovery = 38;
constexpr float movingSpeed = 170, movingIntent = .42f, pogoSpeed = 570;
constexpr int contactBlend = 4, reboundLift = 5, reboundSettle = 14;
constexpr float pogoContactMargin = 35;
constexpr float visualScale(int site) { return site < 0 ? 1.f : .85f; }

struct Pose {
    float hipX, hipY, spine, head, handX, handY, sword, lead, rear, hem, mantle, ribbon;
    float elbow = 0, reach = 0;
};
struct Frame { float phase; Pose pose; };
constexpr Frame poses[Styles][6] = {
    {{0,{}}, {.20f,{-9,7,-.055f,-.017f,-5,4,-.12f,3,-3,-.09f,-.045f,-.15f}},
     {.39f,{9,-3,.09f,-.065f,5,-2,.025f,7,-7,.04f,.03f,-.07f}},
     {.58f,{9,4,.10f,-.035f,4,1,.045f,5,-3,.19f,.11f,.07f}},
     {.76f,{1,5,.039f,.021f,-1,1,.018f,0,-1,.09f,.05f,.18f}}, {1,{}}},
    {{0,{}}, {.20f,{-6,3,-.038f,-.046f,-5,3,-.09f,1,4,-.16f,-.09f,-.19f}},
     {.39f,{12,-2,.104f,-.076f,5,-3,.045f,10,-6,.024f,.04f,-.105f}},
     {.58f,{8,3,.088f,-.045f,2,2,.055f,4,-4,.17f,.10f,.034f}},
     {.76f,{3,3,.046f,.005f,-2,2,.02f,-3,3,.09f,.035f,.13f}}, {1,{}}},
    {{0,{}}, {.20f,{-6,1,-.064f,.012f,-5,3,-.145f,15,7,-.12f,-.08f,-.13f}},
     {.39f,{7,-5,.082f,-.074f,4,-4,.04f,23,-9,.025f,.047f,-.045f}},
     {.58f,{5,2,.107f,-.048f,4,2,.055f,18,5,.18f,.13f,.12f}},
     {.76f,{-2,5,.023f,.016f,0,2,.07f,6,12,.14f,.06f,.21f}}, {1,{}}},
    {{0,{}}, {.20f,{1,10,.094f,.061f,-3,7,.075f,8,3,.12f,.08f,.16f}},
     {.39f,{-1,-7,-.09f,-.073f,4,-3,-.04f,13,-6,-.06f,-.03f,.083f}},
     {.58f,{-4,-4,-.104f,-.088f,3,-3,-.075f,12,2,-.22f,-.12f,-.10f}},
     {.76f,{-2,4,.02f,-.023f,-2,2,-.027f,5,7,-.12f,-.055f,-.19f}}, {1,{}}},
    {{0,{}}, {.20f,{-3,-2,-.071f,-.038f,-4,-4,-.09f,18,11,-.10f,-.065f,-.14f}},
     {.39f,{5,3,.068f,.045f,5,2,.04f,18,3,-.045f,.065f,-.09f}},
     {.58f,{5,6,.078f,.063f,2,3,.063f,8,12,.21f,.126f,.12f}},
     {.76f,{-2,3,-.04f,.026f,-2,1,.043f,0,8,.10f,.04f,.195f}}, {1,{}}},
    {{0,{}}, {.20f,{-4,4,-.042f,-.009f,-3,-4,-.08f,4,-2,-.11f,-.08f,-.135f}},
     {.39f,{10,9,.102f,.062f,3,3,.055f,5,-4,.064f,.07f,.045f}},
     {.58f,{8,12,.117f,.075f,2,4,.04f,6,-2,.205f,.115f,.145f}},
     {.76f,{-2,6,.025f,.031f,-2,1,-.012f,-1,4,.10f,.047f,.20f}}, {1,{}}},
    // Return cut: low loaded hand, torso changes direction before the manto.
    {{0,{}}, {.14f,{-9,11,-.16f,.07f,-13,13,.31f,-8,7,-.17f,-.086f,-.21f,.28f,.14f}},
     {.32f,{4,6,.06f,-.04f,8,9,.10f,5,-10,-.19f,-.107f,-.28f,-.05f,.36f}},
     {.50f,{10,-5,.18f,-.095f,18,-14,-.12f,16,5,.07f,.052f,-.11f,-.13f,.48f}},
     {.73f,{2,7,-.05f,.027f,4,-6,-.15f,-6,7,.21f,.09f,.15f,.29f,.23f}}, {1,{}}},
    // Finisher: braced rear leg, forward step, long outer sweep and cross-body recovery.
    {{0,{}}, {.17f,{-14,16,-.22f,.072f,-16,4,-.23f,4,11,-.23f,-.15f,-.22f,.38f,.28f}},
     {.32f,{5,1,.09f,-.072f,9,-13,-.14f,21,-14,-.066f,-.05f,-.32f,-.12f,.43f}},
     {.46f,{22,10,.24f,-.093f,26,10,.05f,24,-13,.24f,.16f,.056f,-.14f,.58f}},
     {.72f,{9,16,.14f,.044f,7,15,.10f,13,0,.31f,.18f,.23f,.31f,.24f}}, {1,{}}},
    // Air return: both knees tuck in opposite directions, blade comes back across the body.
    {{0,{}}, {.14f,{-8,-5,-.15f,.05f,-12,-9,-.25f,24,-10,.16f,.10f,.25f,.25f,.18f}},
     {.30f,{4,-10,-.15f,-.05f,11,-12,-.12f,28,21,.20f,.11f,.27f,-.07f,.28f}},
     {.48f,{15,6,.23f,-.061f,21,13,.05f,-8,28,-.04f,-.073f,.07f,-.21f,.53f}},
     {.72f,{4,11,.14f,.024f,5,15,.17f,-5,14,-.23f,-.12f,-.15f,.31f,.24f}}, {1,{}}},
    // Charged release: hold is authored separately. Hips and shoulder lead the blade.
    {{0,{-9,10,-.14f,.05f,-12,8,-.10f,0,5,-.10f,-.07f,-.16f,.34f,.18f}},
     {.14f,{-18,19,-.25f,.12f,-19,13,-.28f,1,13,-.27f,-.16f,-.28f,.41f,.22f}},
     {.29f,{7,8,.12f,-.06f,15,-8,-.09f,12,-9,-.17f,-.04f,-.28f,-.08f,.55f}},
     {.51f,{26,15,.28f,-.10f,30,9,.09f,24,-12,.21f,.19f,.16f,-.18f,.67f}},
     {.73f,{9,21,.12f,.032f,13,13,.10f,8,8,.32f,.14f,.26f,.32f,.28f}}, {1,{}}},
    // Riposte: emerges from the low dodge and rises onto the forward foot.
    {{0,{3,17,.13f,-.05f,-10,10,-.11f,8,4,-.12f,-.10f,.12f,.34f,.26f}},
     {.11f,{-9,14,-.14f,.08f,-11,10,.24f,-6,10,-.17f,-.10f,.14f,.39f,.26f}},
     {.29f,{12,1,.17f,-.05f,16,1,.01f,15,-11,-.13f,-.065f,-.08f,-.18f,.56f}},
     {.45f,{17,-3,.18f,-.076f,24,-7,-.11f,21,1,.15f,.093f,-.09f,-.16f,.62f}},
     {.71f,{5,8,.04f,.02f,8,-4,-.09f,4,9,.22f,.13f,.21f,.26f,.27f}}, {1,{}}}
};
inline Pose sample(Style style, float t) {
    const auto &keys = poses[style];
    int i = 1;
    while (i < 5 && t > keys[i].phase) ++i;
    float u = Motion::ease((t - keys[i-1].phase) / (keys[i].phase - keys[i-1].phase));
    const auto &a = keys[i-1].pose, &b = keys[i].pose;
    return {mix(a.hipX,b.hipX,u), mix(a.hipY,b.hipY,u), mix(a.spine,b.spine,u), mix(a.head,b.head,u),
            mix(a.handX,b.handX,u), mix(a.handY,b.handY,u), mix(a.sword,b.sword,u),
            mix(a.lead,b.lead,u), mix(a.rear,b.rear,u), mix(a.hem,b.hem,u),
            mix(a.mantle,b.mantle,u), mix(a.ribbon,b.ribbon,u),
            mix(a.elbow,b.elbow,u), mix(a.reach,b.reach,u)};
}

struct Trail {
    struct PoseSample { Blade blade; int tick; };
    static constexpr unsigned capacity = 12;
    PoseSample path[capacity]{};
    unsigned count = 0, cursor = 0;
    void add(Blade b, int tick) {
        path[cursor++ % capacity] = {b,tick};
        if (count < capacity) ++count;
    }
    void clear() { count = cursor = 0; }
    const PoseSample &age(unsigned i) const { return path[(cursor - 1 - i) % capacity]; }
};
}
