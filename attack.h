#pragma once
#include "vespera.h"

namespace Attacks {
enum Style { Standing, Moving, Aerial, Rising, Plunge, Low, Styles };
struct Timing {
    int first, last, chain, length, sound, trail, stopPercent;
};
// Simulation ticks at 120 Hz. The first and last contact ticks are inclusive.
constexpr Timing timing[Styles] = {
    {5,17,28,37,4,8,100}, {5,17,27,36,4,8,100}, {5,17,27,35,4,8,112},
    {5,17,28,37,4,8,130}, {5,17,29,38,4,8,155}, {5,17,28,37,4,8,100}
};
constexpr int inputWindow = 17, lethalStopPercent = 215, shakeTicks = 13, duelRecovery = 38;
constexpr float movingSpeed = 170, movingIntent = .42f, pogoSpeed = 570;
constexpr int contactBlend = 4, reboundLift = 5, reboundSettle = 14;
constexpr float pogoContactMargin = 35;
constexpr int sandbox = -1, storyDisabled = 0;
// A story gate needs an explicitly authored requirement. Zero keeps the laboratory only.
constexpr int pogoFlags = storyDisabled;
constexpr bool pogoAllowed(int site, bool practice, int flags, int required = pogoFlags) {
    return (site == sandbox && practice) || (site >= 0 && required > 0 && (flags & required) == required);
}
constexpr float visualScale(int site) { return site < 0 ? 1.f : .85f; }

struct Pose {
    float hipX, hipY, spine, head, handX, handY, sword, lead, rear, hem, mantle, ribbon;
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
     {.76f,{-2,6,.025f,.031f,-2,1,-.012f,-1,4,.10f,.047f,.20f}}, {1,{}}}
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
            mix(a.mantle,b.mantle,u), mix(a.ribbon,b.ribbon,u)};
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
