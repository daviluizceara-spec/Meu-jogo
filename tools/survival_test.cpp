#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../room.h"
#include "../controls.h"
#include "survival_route.h"
#include <cassert>
#include <cstdio>

static Input heal() {
    Input in{};
    in.heal = true;
    return in;
}
static Input damage() {
    Input in{};
    in.hurt = true;
    return in;
}
static void step(Combat &c, Motion &m, int ticks, Input in = {}) {
    while (ticks--)
        c.step(m, in, Cut::None);
}
static void health() {
    for (int maximum = 1; maximum <= Vitality::slots; ++maximum) {
        Motion m;
        Combat c;
        c.lab.capacity = maximum;
        c.restart(m, false);
        assert(c.life.hp == maximum && c.life.shownHP == maximum);
        for (int hp = maximum; hp > 0; --hp) {
            step(c, m, 1, damage());
            assert(c.life.hp == hp - 1 && m.struck && m.immunity == 82 && m.stun == 26);
            if (hp == 1)
                break;
            step(c, m, 81, damage());
            assert(c.life.hp == hp - 1 && m.immunity == 1 && c.life.shownHP == hp - 1);
        }
        assert((c.sounds & Vitality::Defeat) && !c.life.alive());
        step(c, m, 160);
        assert(m.grounded && m.collapse == 1 && c.life.shownHP == 0);
        float x = m.x;
        for (int i = 0; i < 140; i++)
            c.step(m, {1, true, true, true, true, true}, Cut::Up);
        assert(c.life.hp == 0 && c.life.energy == 2 && !c.life.channel && c.action.kind == Cut::None &&
               m.x == x);
        c.restart(m, true);
        assert(c.life.hp == maximum && !m.immunity && !m.collapse && !c.life.fallen && c.foe.hp == 4);
    }
    puts("1-8 HP: one loss per 82 ticks, recovery, lethal hit, incapacitation and restart OK");
}
static void healing() {
    Motion m;
    Combat c;
    auto &v = c.life;
    step(c, m, 120, heal());
    assert(!v.channel && v.hp == 5 && v.energy == 2);
    step(c, m, 1, damage());
    step(c, m, 90);
    step(c, m, 83, heal());
    assert(v.hp == 4 && v.channel == 83 && v.energy == 2 && m.focus == 1);
    step(c, m, 1);
    assert(!v.channel && v.energy == 2 && v.hp == 4);
    step(c, m, 84, heal());
    assert(v.hp == 5 && v.energy == 0 && v.bloom && v.shownHP == 4 && (c.sounds & Vitality::Mend));
    step(c, m, 55);
    assert(v.shownHP == 5 && v.shownEnergy == 0 && m.focus == 0);
    v.hp = 2;
    v.add(1);
    step(c, m, 100, heal());
    assert(v.energy == 1 && !v.channel && v.hp == 2);
    step(c, m, 1);
    v.add(12);
    assert(v.energy == 6);
    step(c, m, 240, heal());
    assert(v.energy == 4 && v.hp == 3);
    step(c, m, 1);
    step(c, m, 84, heal());
    assert(v.energy == 2 && v.hp == 4);
    c.restart(m, false);
    c.step(m, {}, Cut::Across);
    step(c, m, 37);
    assert(c.targets[0].hits == 1 && v.energy == 3);
    puts("Heal: 84 ticks, release at tick 83, one use per hold, full/empty/half charge, HUD easing, gong and "
         "cap OK");
}
static void cancel() {
    for (int mode = 0; mode < 7; ++mode) {
        Motion m;
        Combat c;
        c.life.hp = 3;
        step(c, m, 83, heal());
        Input in = heal();
        if (mode == 0)
            in.axis = 1;
        if (mode == 1)
            in.jump = true;
        if (mode == 2)
            in.dash = true;
        if (mode == 3)
            in.hurt = true;
        if (mode == 4) {
            m.y = 510;
            m.grounded = false;
        }
        if (mode == 5)
            m.stun = 9;
        c.step(m, in, mode == 6 ? Cut::Up : Cut::None);
        assert(!c.life.channel && !c.life.bloom && c.life.hp == (mode == 3 ? 2 : 3));
        step(c, m, 110, heal());
        assert(!c.life.channel && c.life.energy == 2 + c.targets[0].hits);
    }
    Motion m;
    Combat c;
    c.restart(m, true);
    c.life.hp = 2;
    auto &v = c.foe;
    v.x = m.x + 305;
    v.y = 655;
    v.aim(m, 305);
    // Test final-tick priority against a real collision, including the fatal case.
    for (int hp = 1; hp <= 2; ++hp) {
        bool hit = false;
        for (int i = 0; i < 100; ++i) {
            Combat trial = c;
            Motion player = m;
            trial.life.hp = hp;
            trial.life.channel = Vitality::duration - 1;
            step(trial, player, 1, heal());
            if (player.struck) {
                assert(trial.life.hp == hp - 1 && trial.life.energy == 2 && !trial.life.bloom &&
                       !trial.life.channel);
                assert(!(trial.sounds & Vitality::Mend) && trial.foe.spent);
                step(trial, player, 40, heal());
                assert(trial.life.hp == hp - 1);
                hit = true;
                break;
            }
            step(c, m, 1);
        }
        assert(hit);
        c.restart(m, true);
        v.x = m.x + 305;
        v.y = 655;
        v.aim(m, 305);
    }
    puts("Cancellation: movement, jump, dash, damage, airborne, stun, attack, enemy hit on final tick "
         "(lethal and nonlethal) OK");
}
static void lab() {
    LabButtons pad;
    Combat c;
    Motion m;
    auto edit = [&](int row, int key) {
        c.lab.cursor = row;
        pad.route({}, 0, &c.lab);
        pad.route({}, key, &c.lab);
        step(c, m, 1);
    };
    pad.route({}, pad.Panel, &c.lab);
    for (int i = 0; i < 10; i++) {
        edit(9, pad.Left);
        edit(10, pad.Left);
    }
    assert(c.life.hp == 1 && c.life.energy == 0);
    for (int i = 0; i < 10; i++) {
        edit(9, pad.Right);
        edit(10, pad.Right);
    }
    assert(c.life.hp == 8 && c.life.energy == 6);
    edit(11, pad.Right);
    assert(c.lab.foeHud && pad.route({}, pad.Heal, &c.lab).heal);
    c.restart(m, true);
    assert(c.lab.foeHud && c.life.hp == 8 && c.life.energy == 2);
    edit(11, pad.Left);
    assert(!c.lab.foeHud);
    puts("Lab controls: HP, Lume, enemy HUD, hold input and quick reset OK");
}
static void gameplay() {
    Motion m;
    Combat c;
    c.restart(m, true);
    int hits = 0, heals = 0;
    for (int k = 0; k < 766; k++) {
        Cut cut = Cut::None;
        Input in = survivalRoute(k, cut);
        for (int j = 0; j < 2; j++) {
            c.step(m, in, j ? Cut::None : cut);
            if (c.sounds & 32)
                ++hits;
            if (c.sounds & Vitality::Mend)
                ++heals;
            assert(c.life.hp == 5 - hits + heals && c.life.energy == 2 + 4 - c.foe.hp - 2 * heals);
            c.sounds = 0;
            in.dash = false;
        }
    }
    assert(hits == 2 && heals == 2 && c.life.hp == 5 && c.foe.phase == Vespera::Gone);
    puts("Gameplay: 2 hits received, 4 single-hit grants, 2 completed heals, 5 HP and 2 Lume at end OK");
}
int main() {
    health();
    healing();
    cancel();
    lab();
    gameplay();
}
