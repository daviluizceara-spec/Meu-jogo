#include "../room.h"
#include "pair_route.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
static void controls() {
    Motion m;
    Combat c;
    c.restart(m, true, true);
    c.foe.enter(Vespera::Gone);
    c.foe.hp = 0;
    assert(!c.cleared());
    c.nacar.enter(Nacar::Shatter);
    c.nacar.hp = 0;
    assert(!c.cleared());
    c.nacar.enter(Nacar::Gone);
    assert(c.cleared());
    c.switchRoom(m);
    assert(!c.pair && m.arena && !c.cleared());
    c.switchRoom(m);
    assert(!c.pair && !m.arena);
    c.switchRoom(m);
    assert(m.sanctum && m.arena && !c.pair);
    c.switchRoom(m);
    assert(c.pair && m.arena && !m.sanctum && c.nacar.hp == 3 && c.foe.hp == 4);
    // A single sweep can hit both, but never twice per enemy.
    c.foe.x = 2020;
    c.foe.y = 676;
    c.nacar.x = 1880;
    c.nacar.y = 676;
    c.action = {Cut::Across, 1, 5, false};
    Blade sweep{{1860, 675}, {2040, 675}};
    c.duel(m, sweep);
    assert(c.nacar.hp == 2 && c.foe.hp == 3 && c.life.energy == 4 && c.freeze == 5);
    c.duel(m, sweep);
    assert(c.nacar.hp == 2 && c.foe.hp == 3 && c.life.energy == 4);
    puts("Room cycle, two-enemy clear condition, shared strike and one Lume per target OK");
}
static void sword() {
    for (int face : {-1, 1})
        for (bool air : {false, true})
            for (Cut cut : {Cut::Across, Cut::Up, Cut::Down}) {
                Motion m;
                Combat c;
                c.restart(m, true, true);
                m.face = face;
                m.y = air ? 590 : 900;
                m.grounded = !air;
                m.air = air;
                m.grace = 0;
                auto &n = c.nacar;
                n.face = -face;
                n.x = m.x + face * (cut == Cut::Across ? (air ? 129 : 188) : cut == Cut::Up ? 104 : 132);
                n.y = cut == Cut::Across ? m.y - (air ? 210 : 151)
                      : cut == Cut::Up   ? m.y - 282
                      : air              ? m.y + 52
                                         : 771;
                n.enter(Nacar::Recoil);
                int hits = 0;
                for (int j = 0; j < 40; ++j) {
                    int before = n.hp;
                    c.step(m, {}, j ? Cut::None : cut);
                    if (n.hp != before) {
                        assert(n.phase == Nacar::Wound && n.airHit == air && n.reaction == cut);
                        assert(n.vx * face > 0 && (cut == Cut::Down ? n.vy > 0 : n.vy < 0));
                        hits++;
                    }
                }
                assert(hits == 1 && n.hp == 2 && c.life.energy == 3);
            }
    puts("Nacar: 12 animated sword hits, ground/air, horizontal/up/down, left/right, distinct recoil OK");
}
static void thrust() {
    for (int dir : {-1, 1}) {
        for (int range = 130; range <= 480; range += 25) {
            for (int plan = 0; plan < 4; plan++) {
                Combat c;
                Motion m;
                c.restart(m, true, true);
                c.foe.hp = 0;
                c.foe.enter(Vespera::Gone);
                auto &n = c.nacar;
                n.face = dir;
                n.x = m.x - dir * range;
                n.y = plan < 2 ? 708 : 470;
                n.enter(Nacar::Pursue);
                n.age = 16;
                m.y = plan < 2 ? 900 : 610;
                m.grounded = plan < 2;
                c.duel(m, {});
                assert(n.phase == Nacar::Prime && c.sounds == Nacar::Draw);
                float X = n.goalX, Y = n.goalY;
                if (plan == 1)
                    m.y = 610;
                if (plan == 3)
                    m.y = 900;
                for (int j = 0; j < Nacar::warning + Nacar::rush; j++) {
                    c.duel(m, {});
                    if (j < Nacar::warning)
                        assert(!n.dangerous() && !n.spent);
                    assert(n.face == dir && n.goalX == X && n.goalY == Y);
                }
                assert(n.phase == Nacar::Recoil && n.spent == (plan % 2 == 0));
                assert(c.life.hp == (plan % 2 == 0 ? 4 : 5));
            }
        }
        Combat c;
        Motion m;
        c.restart(m, true, true);
        auto &n = c.nacar;
        n.face = dir;
        n.x = m.x - dir * 206;
        n.y = 733;
        n.enter(Nacar::Jet);
        n.age = 10;
        c.incoming(n, m, 9);
        assert(!n.spent);
        n.x += dir * 2;
        c.incoming(n, m, 9);
        assert(n.spent && c.life.hp == 4);
        n.spent = false;
        c.incoming(n, m, 9);
        assert(c.life.hp == 4 && !n.spent);
        c.action = {Cut::Up, dir, 5, false};
        c.strike(n, n, {{n.x - 20, n.y + 138}, {n.x + 20, n.y + 138}});
        assert(n.hp == 3);
        n.hp = 1;
        c.strike(n, n, {{n.x, n.y}, {n.x + 20, n.y}});
        assert(n.phase == Nacar::Shatter && !n.dangerous());
    }
    puts("120 thrust trials: 15 distances, both directions, locked ground/air aim and dodges. Needle "
         "boundary, immunity, harmless streamers and interruption OK");
}
static void route() {
    Combat c;
    Motion m;
    c.restart(m, true, true);
    int states = 0, health = 0, cues = 0, shots = 0;
    for (int k = 0; k < pairFrames; k++) {
        Cut cut = Cut::None;
        Input in = pairRoute(k, cut);
        for (int j = 0; j < 2; j++) {
            c.step(m, in, j ? Cut::None : cut);
            in.dash = false;
            states |= 1 << c.nacar.phase;
            assert(!c.foe.committed() || !c.nacar.committed());
            if (c.sounds & 32)
                health++;
            if (c.sounds & Nacar::Pierce)
                shots++;
            cues |= c.sounds;
            c.sounds = 0;
        }
    }
    assert(c.cleared() && states == 1023 && health == 2 && shots == 3 && c.life.hp == 4 &&
           c.life.energy == 6);
    assert(((cues >> 21) & 31) == 31 && (cues & Vitality::Mend));
    puts("Gameplay: ten states, five Nacar cues, three thrusts, seven successful cuts, two hits taken, one "
         "heal, both enemies defeated OK");
}
static void endurance() {
    Combat c;
    Motion m;
    c.restart(m, true, true);
    unsigned seed = 823;
    int darts = 0, dives = 0, deaths = 0;
    for (int i = 0; i < 80000; i++) {
        if (!c.life.alive() || c.cleared()) {
            if (!c.life.alive())
                deaths++;
            c.restart(m, true, true);
        }
        seed = 1664525 * seed + 1013904223;
        Input in{((i / 220) % 3) - 1.f, seed % 13 == 0, false, seed % 88 == 0};
        c.step(m, in, seed % 53 ? Cut::None : Cut(1 + seed % 3));
        auto &n = c.nacar;
        assert(!(n.committed() && c.foe.committed()));
        assert(n.x >= 126 && n.x <= room - 126 && n.y >= 190 && n.y <= 779 && n.hp >= 0 && n.hp <= 3);
        assert(c.life.hp >= 0 && c.life.hp <= 5 && c.life.energy >= 0 && c.life.energy <= 6);
        darts += !!(c.sounds & Nacar::Pierce);
        dives += !!(c.sounds & Vespera::Slice);
        c.sounds = 0;
    }
    assert(darts > 0 && dives > 0);
    printf("80000 mixed steps: %d thrusts, %d dives, %d defeats, no overlapping attack commitments or range "
           "errors OK\n",
           darts, dives, deaths);
}
static void corners() {
    // Hold the target at each wall and restore HP to observe scheduling over twenty seconds.
    for (int side : {-1, 1}) {
        Motion m;
        Combat c;
        c.restart(m, true, true);
        float edge = side == 1 ? Motion::half : room - Motion::half;
        m.x = edge;
        c.nacar.x = edge + side * 470;
        c.nacar.face = -side;
        c.foe.x = edge + side * 700;
        c.foe.face = -side;
        int jets = 0, dives = 0;
        for (int i = 0; i < 2400; ++i) {
            c.life.hp = c.life.maximum;
            c.step(m, {}, Cut::None);
            m.x = edge;
            jets += !!(c.sounds & Nacar::Pierce);
            dives += !!(c.sounds & Vespera::Slice);
            assert(!(c.nacar.committed() && c.foe.committed()));
            c.sounds = 0;
        }
        assert(jets >= 5 && dives >= 5);
        printf("Wall %d: %d Nacar attacks, %d Vespera attacks, no flank loop OK\n", side, jets, dives);
    }
}
int main() {
    controls();
    sword();
    thrust();
    route();
    corners();
    endurance();
}
