#pragma once
// C++11+; no SDL or platform dependencies.
#include <cmath>
#include <cstdint>
namespace ruins_npc {
enum class State { Idle, Talk, Interact };
struct Pose { int frame; float scale_y; float offset_x; bool finished; };
// time_ms must be elapsed since state started, not global frame counter.
// frame indices match each character's 3x2 atlas: 0–1 idle, 2–3 talk, 4–5 interact.
inline Pose sample(State state, std::uint64_t time_ms) {
    const float pi=3.14159265359f;
    if(state==State::Interact) {
        if(time_ms>=1050) return {0,1.f,0.f,true};
        if(time_ms<200) return {0,1.f,0.f,false};
        if(time_ms<550) return {4,1.f,0.f,false};
        if(time_ms<900) return {5,1.f,0.f,false};
        return {0,1.f,0.f,false};
    }
    if(state==State::Talk) {
        unsigned t=static_cast<unsigned>(time_ms%1500);
        return {t<900?2:3,1.f,0.f,false};
    }
    unsigned t=static_cast<unsigned>(time_ms%4000);
    float breathe=1.f+.003f*std::sin(2.f*pi*float(t)/4000.f);
    return {t<2400?0:1,breathe,0.f,false};
}
}
