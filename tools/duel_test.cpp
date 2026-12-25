#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../room.h"
#include "../controls.h"
#include "duel_route.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
// Exercise the actual arm animation against the vulnerable volumes in both directions.
static void strikes() {
    for (int dir : {-1, 1})
        for (bool air : {false, true})
            for (auto kind : {Cut::Across, Cut::Up, Cut::Down}) {
                Motion m;
                Combat c;
                c.restart(m, true);
                m.face = dir;
                m.y = air ? 590 : 900;
                m.grounded = !air;
                m.air = air;
                m.grace = 0;
                auto &v = c.foe;
                v.face = -dir;
                v.x = m.x + dir * (kind == Cut::Across ? 247 : kind == Cut::Up ? 122 : 168);
                v.y = air               ? (kind == Cut::Across ? 460
                                           : kind == Cut::Up   ? 322
                                                               : 640)
                      : kind == Cut::Up ? 594
                                        : 720;
                v.enter(Vespera::Recover);
                int count = 0, paused = 0;
                for (int n = 0; n < 46; n++) {
                    bool frozen = c.freeze > 0;
                    float t = v.time;
                    int hp = v.hp;
                    c.step(m, {}, n ? Cut::None : kind);
                    if (frozen) {
                        assert(v.time == t);
                        paused++;
                    }
                    if (hp != v.hp) {
                        assert(c.action.active() && v.reaction == kind && v.airHit == air && v.vx * dir > 0);
                        count++;
                    }
                }
                int expected = kind == Cut::Across ? (air ? 6 : 5) : kind == Cut::Up ? 7 : air ? 8 : 5;
                assert(paused == expected && count == 1 && v.hp == 3);
            }
    puts("12 animated sword cases: ground and air, left and right, horizontal/up/down; distinct recoil, one "
         "hit and exact pause OK");
}
static void lanes() {
    // Hold a stationary target at standing height or jump apex after takeoff.
    for (int dir : {1, -1})
        for (int range = 100; range < 480; range += 20)
            for (int height : {645, 770, 900})
                for (int after : {610, 900}) {
                    Motion m;
                    Combat c;
                    c.restart(m, true);
                    auto &v = c.foe;
                    v.x = m.x - dir * range;
                    v.face = dir;
                    v.y = 655;
                    m.y = height;
                    m.grounded = height == 900;
                    v.aim(m, range);
                    float targetY = v.lineY;
                    m.y = after;
                    int duration = v.windup;
                    for (int n = 0; n < duration + 38; n++) {
                        c.duel(m, {});
                        assert(v.face == dir && v.lineY == targetY);
                        if (n + 1 < duration)
                            assert(!v.dangerous() && !v.spent);
                    }
                    assert(v.spent == ((height == 900) == (after == 900)));
                    assert(v.phase == Vespera::Recover && v.recovery == (v.spent ? 60 : 82));
                }
    puts("228 lane cases: 19 starting ranges, both sides, 3 initial and 2 final heights. Locked aim, "
         "avoidance and recovery OK");
}
static void reply() {
    // Simulate the entire pair. The first, locked pass misses.
    // On the second, try standing still, a held jump or dashing through.
    for (int face : {-1, 1})
        for (int hp : {1, 2})
            for (bool high : {false, true})
                for (int choice = 0; choice < 3; ++choice) {
                    Motion m;
                    Combat c;
                    c.restart(m, true);
                    m.x = 1920;
                    auto &v = c.foe;
                    v.x = m.x - face * 305;
                    v.y = 640;
                    v.hp = hp;
                    v.face = face;
                    m.grounded = !high;
                    m.y = high ? 650 : 900;
                    v.aim(m, 305);
                    assert(v.high == high && !v.returning);
                    m.y = high ? 900 : 610;
                    for (int j = v.windup + 38; j; --j)
                        c.duel(m, {});
                    assert(v.backswing() && !v.high && v.windup == 52 && (c.sounds & Vespera::Answer));
                    m.y = 900;
                    m.grounded = true;
                    c.sounds = 0;
                    int hit = 0, launches = 0;
                    for (int n = 0; n < 110 && v.phase != Vespera::Recover; n++) {
                        Input cmd{};
                        if (choice == 1)
                            cmd.jump = n >= 18;
                        if (choice == 2 && n >= 18) {
                            cmd.axis = -face;
                            cmd.dash = n == 18;
                        }
                        c.step(m, cmd, Cut::None);
                        assert(v.face == face && !(c.sounds & Vespera::Answer));
                        if (c.sounds & 32)
                            ++hit;
                        if (c.sounds & Vespera::Slice)
                            ++launches;
                        c.sounds = 0;
                    }
                    assert(launches == 1 && hit == (choice == 0));
                    assert(v.phase == Vespera::Recover && v.recovery == 100);
                }
    puts("24 paired dives: high/low, both sides, 1/2 HP, stationary/jump/dash. One warning, locked return "
         "and recovery OK");
}
static void pressure() {
    Motion m;
    Combat c;
    c.restart(m, true);
    m.x = 1920;
    int climbs = 0, recoil = 0;
    for (int k = 0; k < 600 && c.foe.alive(); k++) {
        float dx = c.foe.x - m.x;
        float axis = fabsf(dx) > 170 ? (dx > 0 ? 1.f : -1.f) : 0;
        c.step(m, {axis, false, false}, k % 38 ? Cut::None : Cut::Up);
        if (c.sounds & 32)
            ++recoil;
        c.sounds = 0;
        if (c.foe.phase == Vespera::BreakAway && c.foe.age == 22) {
            assert(c.foe.y < 480 && c.foe.hp == 2 - climbs);
            ++climbs;
        }
    }
    assert(climbs == 2 && recoil == 2 && !c.foe.alive());
    c.restart(m, true);
    c.lab.stop = 0;
    auto &v = c.foe;
    v.enter(Vespera::Dive);
    v.age = 15;
    v.distance = 140;
    v.hp = 1;
    c.action = {Cut::Up, 1, 9, false};
    c.blade = {v.head(), v.head()};
    c.duel(m, c.blade);
    assert(v.phase == Vespera::Fall && !v.dangerous() && !c.freeze);
    puts("Rapid repeated uppercuts trigger evasive climb. Last hit interrupts dive with hitstop disabled OK");
}
int main() {
    strikes();
    lanes();
    reply();
    pressure();
    Combat c;
    Motion m;
    c.lab.edge = 14;
    c.restart(m, true);
    assert(c.lab.edge == 14 && m.arena && c.foe.hp == 4);
    c.lab.edge = 12;
    int contacts = 0, reactions = 0, dive = 0, phaseMask = 0, signals = 0;
    int duration = 0, misses = 0;
    for (int k = 0; k < 678; k++) {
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
    assert(phaseMask == 2047 && contacts == 4 && dive == 5 && reactions == 1 && misses == 2 &&
           duration == 62 + 62 + 64 + 52 + 54);
    assert((signals & 262016) == 262016);
    assert(c.foe.phase == Vespera::Gone && !c.foe.alive());
    for (int i = 0; i < 250; i++)
        c.step(m, {}, i % 44 ? Cut::None : Cut::Across);
    assert(c.foe.hp == 0 && !m.stun);
    puts("Demo: 11 states, 5 dives, 3 dodges, 1 interruption, 1 recoil, 4 blade hits, death, all eleven "
         "enemy cues OK");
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
        if (c.foe.phase == Vespera::Gone || !c.life.alive())
            c.restart(m, true);
        float axis = (i / 240) % 2 ? -1.f : 1.f;
        c.step(m, {axis, seed % 11 == 0, false, seed % 141 == 0}, seed % 56 ? Cut::None : Cut(1 + seed % 3));
        assert(m.x >= 47 && m.x <= room - 47 && m.y > 0 && m.y <= 900);
        assert(c.life.hp >= 0 && c.life.hp <= c.life.maximum && c.life.energy >= 0 &&
               c.life.energy <= Vitality::capacity);
        assert(c.foe.hp >= 0 && c.foe.hp <= 4 && c.foe.x >= 180 && c.foe.x <= room - 180 && c.foe.y < 900);
    }
    puts("60000 mixed duel ticks with edges, interrupts and resets OK");
}
