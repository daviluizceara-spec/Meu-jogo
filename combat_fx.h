#pragma once
#include "combat_fx_data.h"

namespace CombatFeedback {
inline const Binding &definition(Cue cue) { return binding[unsigned(cue)]; }
inline Clip clip(Cue cue, Material material = Material::Default) {
    const auto &event = definition(cue);
    if (material!=Material::Default && event.material[unsigned(material)]!=Clip::Count)
        return event.material[unsigned(material)];
    return event.sound;
}

struct Event {
    Cue cue{};
    Point2 at{};
    float angle=0, strength=1;
    int face=1, option=0;
    Material material=Material::Default;
    unsigned tick=0;
};
struct Feed {
    static constexpr unsigned capacity=32;
    Event events[capacity]{};
    unsigned clock=0, written=0;
    mutable unsigned heard=0;

    void push(Event event) {
        event.tick=clock;
        events[written++%capacity]=event;
    }
    unsigned first() const { return written>capacity ? written-capacity : 0; }
    const Event &get(unsigned id) const { return events[id%capacity]; }
};
}
