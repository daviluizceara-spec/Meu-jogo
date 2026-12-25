// Compare revisions with identical input. Build this source against each revision's headers.
#include "actor.h"
#include <cstdio>

int main() {
    puts("interval_ticks,duel_ticks,dives,damage_received,hp_left");
    for (int interval = 30; interval <= 54; interval += 2) {
        Motion m;
        Combat c;
        c.restart(m, true);
        m.x = 1920;
        int hits = 0, dives = 0, tick = 0;
        for (; tick < 1200 && c.foe.alive(); ++tick) {
            float dx = c.foe.x - m.x;
            float axis = fabsf(dx) > 170 ? (dx > 0 ? 1.f : -1.f) : 0;
            c.step(m, {axis, false, false}, tick % interval ? Cut::None : Cut::Up);
            hits += (c.sounds & 32) != 0;
            dives += (c.sounds & Vespera::Slice) != 0;
            c.sounds = 0;
        }
        printf("%d,%d,%d,%d,%d\n", interval, tick, dives, hits, c.foe.hp);
    }
}
