#pragma once
#include "region.h"
#include "abilities.h"

namespace Progression {
using namespace Ruins;
struct Discovery {
    Site site;
    Feature feature;
    int occurrence;
    Abilities::Power power;
    const char *prompt;
    const Point *anchor() const {
        const auto &l = level(site);
        int left = occurrence;
        for (int i=0; i<l.n; ++i)
            if (l.points[i].kind == feature && left-- == 0) return &l.points[i];
        return nullptr;
    }
};
constexpr Discovery discoveries[] = {
    {Bell,RopeGift,0,Abilities::Rope,"Recolher a corda do peregrino"},
    {Spring,Hint,0,Abilities::Dash,"Inspecionar o fio da corrente"},
    {Steps,Launch,0,Abilities::Dash,"Inspecionar o impulso"},
    {Steps,Hint,1,Abilities::Vertical,"Ler a marca do calcário"}
};
struct Reward { Flag condition; Abilities::Mask powers; };
constexpr Reward rewards[] = {
    {Clasp,Abilities::Vertical}, {Chime,Abilities::Wall | Abilities::Well},
    {Echo,Abilities::Pogo | Abilities::Echo}, {Victory,Abilities::Dash | Abilities::DoubleDash},
    {Wind,Abilities::Wind}, {Glass,Abilities::Glass},
    {Feather,Abilities::Feather}, {Plume,Abilities::Plume}
};
inline Abilities::Mask earned(int flags, Abilities::Mask saved) {
    for (auto reward : rewards)
        if (flags & reward.condition) saved |= reward.powers;
    return saved;
}
inline int maxLume(Abilities::Mask found) {
    return Abilities::baseLume + ((found & (Abilities::Veteran | Abilities::Well)) ? Abilities::reserveBonus : 0);
}
inline int maxHealth(Abilities::Mask found) {
    return Abilities::baseHealth + Abilities::healthBonus * (!!(found & Abilities::Feather) + !!(found & Abilities::Plume));
}
}
