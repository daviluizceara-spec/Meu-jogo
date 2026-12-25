#include "../room.h"
#include "advanced_route.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <cmath>

static void check(const Motion &m) {
    assert(std::isfinite(m.x + m.y + m.vx + m.vy + m.lean + m.wind + m.lag + m.cam + m.camY));
    assert(m.x >= Motion::half && m.x <= room - Motion::half && m.y > 0 && m.y <= 900);
    for (auto b : blocks)
        if (!b.ledge && m.overlap(b))
            assert(m.y <= b.y || m.y - Motion::tall >= b.y + b.h);
}
static void run(Motion &m, int n, float axis = 0) {
    for (int i = 0; i < n; i++) {
        m.step({axis, false, false});
        check(m);
    }
}
int main() {
    Motion simultaneous;
    simultaneous.step({1, true, true, true});
    assert(!simultaneous.grounded && simultaneous.vy < 0 && !simultaneous.burst);
    for (int tick = 0; tick < 6; tick++)
        simultaneous.step({1, true, false});
    assert(simultaneous.started && simultaneous.airDash && simultaneous.y < 860);
    puts("Simultaneous jump and dash preserve takeoff OK");
    for (int dir : {-1, 1}) {
        Motion m;
        m.step({float(dir), false, false, true});
        assert(m.started && m.burst && !m.airDash);
        run(m, 19);
        float distance = (m.x - 455) * dir;
        assert(distance > 265 && distance < 310);
        m.step({0, false, false, true});
        assert(!m.started && !m.burst);
        Motion jump;
        jump.step({0, true, false});
        for (int k = 0; k < 54; ++k)
            jump.step({0, true, false});
        float before = jump.y;
        jump.step({float(dir), false, false, true});
        run(jump, 19);
        assert(jump.airUsed && jump.airDash && jump.y == before);
        run(jump, 21);
        jump.step({0, false, false, true});
        assert(!jump.started && !jump.grounded);
        run(jump, 80);
        assert(jump.grounded && !jump.airUsed);
        jump.step({0, false, false, true});
        assert(jump.started);
        Motion wall;
        wall.x = dir > 0 ? 1143 : 47;
        wall.y = 770;
        wall.vy = 870;
        wall.grace = 0;
        wall.grounded = false;
        wall.step({float(dir), false, false});
        assert(wall.wall == dir && wall.vy == 185);
        run(wall, 5, -dir);
        wall.step({float(-dir), true, true});
        assert(wall.kicked && wall.vx * dir < 0 && wall.vy < -1000);
        run(wall, 14, dir);
        assert(wall.vx * dir < 0);
        Motion block;
        block.x = dir > 0 ? 1050 : 150;
        block.step({float(dir), false, false, true});
        run(block, 19, dir);
        assert(block.x == (dir > 0 ? 1143 : 47) && !block.burst);
        printf("dir %+d | dash %.1f px, cooldown, air limit and landing recharge, wall stop, slide and grace "
               "jump OK\n",
               dir, distance);
    }
    Motion hit;
    Combat c;
    c.step(hit, {}, Cut::Across);
    c.step(hit, {0, false, false, false, true}, Cut::Up);
    assert(hit.struck && hit.stun && hit.vx < 0 && hit.vy < 0 && !c.queue && c.action.kind == Cut::None);
    c.step(hit, {0, false, false, true, true}, Cut::None);
    assert(!hit.struck && !hit.burst);
    run(hit, 90);
    assert(hit.grounded && !hit.stun && !hit.immunity);
    c.freeze = 5;
    c.step(hit, {0, false, false, true}, Cut::None);
    for (int j = 0; j < 5; ++j)
        c.step(hit, {}, Cut::None);
    assert(hit.started);
    c.step(hit, {0, false, false, false, true}, Cut::None);
    assert(hit.struck && !hit.burst);
    puts("Damage interrupt, invulnerability, recovery and dash input during hitstop OK");
    Motion route;
    Combat demo;
    int ground = 0, air = 0, slides = 0, kicks = 0, hits = 0;
    for (int i = 0; i < 794; ++i) {
        Cut cut;
        auto cmd = advancedRoute(i, demo.lab, cut);
        for (int j = 0; j < 2; ++j) {
            int wall = route.wall;
            demo.step(route, cmd, j ? Cut::None : cut);
            check(route);
            cmd.hurt = cmd.dash = false;
            if (route.started)
                (route.airDash ? air : ground)++;
            if (route.wall && !wall)
                ++slides;
            kicks += route.kicked;
            hits += route.struck;
        }
    }
    printf("Demo: %d ground, %d air, %d slides, %d kicks, %d reactions\n", ground, air, slides, kicks, hits);
    assert(ground == 2 && air == 4 && slides == 2 && kicks == 2 && hits == 3);
    for (auto t : demo.targets)
        assert(t.hits == 1);
    for (int sign : {1, -1}) {
        Settings lab;
        for (int i = 4; i < Settings::rows; ++i) {
            lab.cursor = i;
            for (int k = 0; k < 70; k++)
                lab.change(sign);
        }
        assert(lab.rush == (sign > 0 ? 2400 : 950) && lab.flight == lab.rush &&
               lab.slide == (sign > 0 ? 400 : 60));
        assert(lab.kick == (sign > 0 ? 1250 : 800) && lab.recoil == (sign > 0 ? 950 : 250));
        Motion m;
        unsigned seed = 517;
        float axis = 1;
        for (int j = 0; j < 100000; j++) {
            seed = 1664525 * seed + 1013904223u;
            if (j % 110 == 0)
                axis = seed & 64 ? 1 : -1;
            m.step({axis, (seed >> 26) < 13, false, seed % 79 == 0, seed % 263 == 0}, lab);
            check(m);
        }
    }
    puts("200000 advanced ticks at minimum and maximum lab values, solid collision and finite state OK");
}
