#pragma once
#include <stdint.h>

struct SimulationClock {
    uint64_t origin, frequency, processed=0;
    unsigned take(uint64_t now){
        auto due=(now-origin)*120/frequency;
        auto count=due-processed;
        processed=due;
        // Bound recovery from suspend or a long I/O stall.
        return count>12?12:unsigned(count);
    }
    uint64_t frame(uint64_t now) const {return (now-origin)*60/frequency;}
    void reset(uint64_t now){origin=now;processed=0;}
};
