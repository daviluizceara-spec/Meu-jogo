#include <initializer_list>
#include "../motion.h"
#include "../simulation_clock.h"
#include <cassert>
#include <cstdio>
#include <cmath>
static float heightFor(int hold) {
    Motion m;
    float peak = m.y;
    for (int n = 0; n < 240; n++) {
        m.step({0, n < hold, n == 0});
        peak = fminf(m.y, peak);
    }
    assert(m.grounded && m.y == 900 && m.launches == 1 && m.landings == 1);
    return 900 - peak;
}
static void advance(Motion &m, int ticks, float x = 0) {
    for (int k = 0; k < ticks; k++)
        m.step({x, false, false});
}

static void corners(){
    constexpr Block overhang[]={{240,400,250,32,false}};
    constexpr Block joined[]={{0,400,240,32,false},{240,400,250,32,false}};
    auto rising=[](float x,Motion::Layout layout){
        Motion m;
        m.x=x; m.y=709; m.vy=-950;
        m.grounded=false; m.held=true; m.terrain=layout;
        return m;
    };
    auto left=rising(204,{1,overhang});
    left.step({0,true,false});
    auto right=rising(523,{1,overhang});
    right.step({0,true,false});
    assert(left.x==193 && right.x==537 && left.vy<0 && right.vy<0);
    auto seam=rising(204,{2,joined});
    seam.step({0,true,false});
    assert(seam.x==204 && seam.y==704 && seam.vy==0);
    Tuning zero;
    zero.movement.corner=0;
    auto off=rising(204,{1,overhang});
    off.step({0,true,false},zero);
    assert(off.x==204 && off.y==704 && off.vy==0);
    puts("Ceiling corner correction on either edge, blocked seam, disabled setting OK");
}

static Motion paced(int fps){
    constexpr unsigned frequency=7200;
    SimulationClock timer{0,frequency};
    Motion motion;
    unsigned ticks=0;
    for(unsigned frame=1;frame<=4*unsigned(fps);++frame){
        auto n=timer.take(frame*frequency/fps);
        while(n--){
            const unsigned t=ticks++;
            bool held=(t%120)<21;
            motion.step({t<210?1.f:-1.f,held,t%120==0});
        }
    }
    assert(ticks==480);
    return motion;
}
static void cadence(){
    auto a=paced(30), b=paced(60), c=paced(144);
    assert(a.x==b.x && b.x==c.x && a.y==b.y && b.y==c.y);
    assert(a.cam==b.cam && b.cam==c.cam && a.camY==b.camY && b.camY==c.camY);
    assert(a.launches==b.launches && b.launches==c.launches);
    SimulationClock clock{0,1200};
    assert(clock.take(2400)==12 && clock.take(2410)==1);
    puts("480 identical physics ticks and camera at 30, 60 and 144 FPS");
}

int main() {
    corners();
    cadence();
    float tap = heightFor(0), medium = heightFor(12), full = heightFor(180);
    assert(tap > 50 && tap < medium && medium < full && full > 280 && full < 300);
    printf("Jump heights (px) tap %.1f / 100 ms %.1f / held %.1f; no auto-repeat\n", tap, medium, full);
    Motion walk;
    advance(walk, 20, .4f);
    assert(walk.vx == 240);
    advance(walk, 15, 1);
    assert(walk.vx == 600);
    advance(walk, 12);
    assert(walk.vx == 0);
    assert(stickAxis(.15f) == 0 && stickAxis(-1) == -1 && stickAxis(1) == 1);
    puts("Walk, sprint, braking, dead zone OK");
    for (int delay : {8, 16}) {
        Motion m;
        m.x = 1666;
        m.y = 725;
        m.vx = 600;
        advance(m, delay, 1);
        assert(!m.grounded);
        m.step({1, true, true});
        assert((m.vy < 0) == (delay == 8));
    }
    for (int dist : {28, 230}) {
        Motion m;
        m.y = 900 - dist;
        m.vy = 620;
        m.grounded = false;
        m.grace = 0;
        m.step({0, true, true});
        advance(m, 36);
        assert(m.landings >= 1 && m.launches == (dist == 28));
    }
    puts("Coyote time and jump buffer, valid and expired OK");
    Motion wall;
    advance(wall, 300, 1);
    assert(wall.x == 1143 && wall.vx == 0);
    advance(wall, 480, -1);
    assert(wall.x == 47);
    wall.x = 4170;
    advance(wall, 120, 1);
    assert(wall.x == 4213);
    wall.x = 4460;
    wall.y = 714;
    advance(wall, 80, 1);
    assert(wall.x == room - 47);
    Motion ledge;
    ledge.y = 725;
    ledge.x = 1500;
    bool crossed = false;
    for (int i = 0; i < 105; i++) {
        ledge.step({1, true, false});
        if (ledge.overlap(blocks[4]) && ledge.y < 545)
            crossed = true;
    }
    assert(crossed && ledge.y == 545 && ledge.grounded);
    Motion below;
    below.x = 1970;
    advance(below, 60);
    assert(below.y == 900);
    puts("Room boundaries, raised blocks, platform ascent, landing and underside OK");
    unsigned seed = 14029;
    Motion m;
    float dir = 0;
    bool press = false;
    float low = 0, high = 0;
    for (int i = 0; i < 120000; i++) {
        seed = 1664525 * seed + 1013904223;
        if (i % 89 == 0)
            dir = (int(seed % 5) - 2) * .5f;
        if (i % 11 == 0)
            press = seed % 3 == 0;
        m.step({dir, press, false});
        assert(std::isfinite(m.x + m.y + m.cam + m.camY + m.wind + m.lag));
        assert(m.x >= 47 && m.x <= room - 47 && m.y <= 900 && m.y > 0);
        assert(m.cam >= -148 && m.cam <= room - width + 148 && m.camY >= -460 && m.camY <= 0);
        for (auto b : blocks)
            if (!b.ledge && m.overlap(b))
                assert(m.y <= b.y || m.y - Motion::tall >= b.y + b.h);
        low = fmaxf(low, m.y - m.camY);
        high = fmaxf(high, 310 - (m.y - m.camY));
    }
    printf("120000 deterministic ticks, %d launches, %d landings; max feet y=%.1f, top overshoot=%.1f\n",
           m.launches, m.landings, low, high);
    assert(low <= 1000 && high == 0);
}
