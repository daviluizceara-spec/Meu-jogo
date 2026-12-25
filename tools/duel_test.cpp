#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../room.h"
#include "../controls.h"
#include "duel_route.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main() {
    Combat c;
    Motion m;
    c.lab.edge = 14;
    c.restart(m, true);
    assert(c.lab.edge == 14 && m.arena && c.foe.hp == 4);
    c.lab.edge = 12;
    int contacts = 0, reactions = 0, dive = 0, phaseMask = 0, signals = 0;
    int duration = 0, misses = 0;
    for (int k = 0; k < 550; k++) {
        Cut cut = Cut::None;
        Input cmd = duelRoute(k, cut);
        for (int j = 0; j < 2; j++) {
            int hp = c.foe.hp;
            c.step(m, cmd, j ? Cut::None : cut);
            cmd.dash = false;
            phaseMask |= 1 << c.foe.phase;
            signals |= c.sounds;
            if (c.sounds & 32)
                reactions++;
            if (c.sounds & Vespera::Slice)
                dive++;
            if (hp != c.foe.hp) {
                assert(hp == c.foe.hp + 1 && c.action.active() && c.foe.tagged);
                contacts++;
            }
            if (c.foe.phase == Vespera::Recover && !c.foe.age && !c.foe.spent)
                misses++;
            if (c.foe.phase == Vespera::Coil)
                duration++;
            c.sounds = 0;
        }
    }
    assert(phaseMask == 1023 && contacts == 4 && dive == 3 && reactions == 1 && misses == 2 &&
           duration >= 3 * 64);
    assert((signals & 3968) == 3968);
    assert(c.foe.phase == Vespera::Gone && !c.foe.alive());
    for (int i = 0; i < 250; i++)
        c.step(m, {}, i % 44 ? Cut::None : Cut::Across);
    assert(c.foe.hp == 0 && !m.stun);
    puts("Demo: 10 states, 3 dives, 2 dodges, 1 recoil, 4 blade hits, death, all five enemy cues OK");
    for (int f : {-1, 1}) {
        c.restart(m, true);
        auto &v = c.foe;
        v.x = 2300;
        v.face = f;
        m.x = v.x + f * 810;
        c.step(m, {}, Cut::None);
        assert(v.phase == Vespera::Notice);
        for (int i = 0; i < 420 && v.phase != Vespera::Coil; i++)
            c.step(m, {}, Cut::None);
        assert(v.phase == Vespera::Coil);
        int hits = 0;
        for (int i = 0; i < 130; i++) {
            c.sounds = 0;
            c.step(m, {}, Cut::None);
            if (c.sounds & 32) {
                ++hits;
                assert(v.dangerous() && v.spent && m.vx * f > 0);
            }
        }
        assert(hits == 1);
        c.restart(m, true);
        v.x = 2300;
        v.face = f;
        m.x = v.x - f * 600;
        c.step(m, {}, Cut::None);
        assert(v.phase == Vespera::Hover);
        m.x = v.x + f * 250;
        v.enter(Vespera::Coil);
        v.age = 19;
        c.action = {Cut::Across, -f, 10, false};
        auto h = v.head();
        c.blade = {{h.x - 50, h.y}, h};
        c.duel(m, c.blade);
        assert(v.hp == 3 && v.phase == Vespera::Wound && v.vx * f < 0);
        c.duel(m, c.blade);
        assert(v.hp == 3);
        c.restart(m, true);
        v.x = 2300;
        v.face = f;
        c.action = {Cut::Across, -f, 10, false};
        c.blade = {{2240, 390}, {2330, 400}};
        c.duel(m, c.blade);
        assert(v.hp == 4);
        v.enter(Vespera::Hunt);
        m.x = 100;
        v.x = 2930;
        for (int i = 0; i < 110; i++)
            v.step(m);
        assert(v.phase == Vespera::Patrol);
    }
    puts("Both directions: detection, loss of sight, single strike, interrupted windup, knockback, no wing "
         "hit OK");
    m = Motion{};
    assert(touches({{300, 770}, {700, 770}}, m, 13));
    assert(!touches({{200, 800}, {394, 800}}, m, 13));
    assert(touches({{200, 800}, {395, 800}}, m, 13));
    assert(!touches({{399, 911}, {399, 911}}, m, 13));
    assert(touches({{400, 910}, {400, 910}}, m, 13));
    LabButtons pad;
    pad.route({}, pad.Reset, &c.lab);
    assert(pad.reset);
    pad.route({}, pad.Reset, &c.lab);
    assert(!pad.reset);
    pad.route({}, pad.Swap, &c.lab);
    assert(pad.swap);
    c.restart(m, false);
    assert(!m.arena && m.x == 455);
    c.restart(m, true);
    assert(m.arena && c.foe.hp == 4 && c.foe.phase == Vespera::Hover);
    puts("Blade edges and corners, reset and room switch OK");
    unsigned seed = 38;
    for (int i = 0; i < 60000; ++i) {
        seed = 1664525 * seed + 1013904223;
        if (c.foe.phase == Vespera::Gone)
            c.restart(m, true);
        float axis = (i / 240) % 2 ? -1.f : 1.f;
        c.step(m, {axis, seed % 11 == 0, false, seed % 141 == 0}, seed % 56 ? Cut::None : Cut(1 + seed % 3));
        assert(m.x >= 47 && m.x <= room - 47 && m.y > 0 && m.y <= 900);
        assert(c.foe.hp >= 0 && c.foe.hp <= 4 && c.foe.x >= 180 && c.foe.x <= room - 180 && c.foe.y < 900);
    }
    puts("60000 mixed duel ticks with edges, interrupts and resets OK");
}
