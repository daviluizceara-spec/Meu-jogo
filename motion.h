#pragma once
#include <math.h>
inline float limit(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float mix(float a, float b, float u) { return a + (b - a) * u; }
inline float approach(float a, float b, float amount) { return a + limit(b - a, -amount, amount); }
constexpr float dt = 1.f / 120, pi = 3.14159265f;
constexpr int width = 1920, height = 1080, room = 4640;
struct Block {
    int x, y, w, h;
    bool ledge;
};
constexpr Block blocks[] = {
    {0, 900, room, 500, false},   {-200, -1200, 200, 2100, false}, {room, -1200, 200, 2100, false},
    {1190, 725, 430, 175, false}, {1790, 545, 425, 52, true},      {2410, 378, 510, 52, true},
    {3120, 673, 355, 227, false}, {3660, 490, 390, 52, true},      {4260, 714, 380, 186, false}};
struct Input {
    float axis;
    bool jump;
    bool tap;
};
struct Motion {
    // Feet are the pivot. Vertical coordinates increase downwards.
    static constexpr float half = 47, tall = 272;
    float x = 455, y = 900, vx = 0, vy = 0, cam = -148, camY = 0;
    bool grounded = true, held = false;
    int face = 1, grace = 12, buffer = 0;
    float force = 0, phase = 0, time = 0, stride = 0, sprint = 0, air = 0, fall = 0, impact = 0, wind = 0,
          windV = 0;
    float lag = 0, lagV = 0;
    int launches = 0, landings = 0;
    bool overlap(const Block &b) const { return x + half > b.x && x - half < b.x + b.w; }
    void launch() {
        grounded = false;
        vy = -1250;
        grace = buffer = 0;
        impact = 0;
        ++launches;
    }
    static void spring(float &a, float &v, float target, float f) {
        v += ((target - a) * f * f - 1.55f * f * v) * dt;
        a += v * dt;
    }
    void step(Input input) {
        const bool was = grounded;
        if (input.tap || (input.jump && !held))
            buffer = 14;
        held = input.jump;
        if (grounded)
            grace = 12;
        if (buffer && grace)
            launch();
        if (!held && vy < -580)
            vy = -580;
        float aim = input.axis * 600;
        float accel = aim * vx < 0 ? 9000 : aim == 0 ? (grounded ? 6000 : 3400) : (grounded ? 5200 : 4200);
        vx = approach(vx, aim, accel * dt);
        if (fabsf(vx) > 5)
            face = vx > 0 ? 1 : -1;
        float nx = x + vx * dt;
        for (auto b : blocks) {
            if (b.ledge || y <= b.y || y - tall >= b.y + b.h)
                continue;
            if (x + half <= b.x && nx + half > b.x) {
                nx = b.x - half;
                vx = 0;
            }
            if (x - half >= b.x + b.w && nx - half < b.x + b.w) {
                nx = b.x + b.w + half;
                vx = 0;
            }
        }
        float speed = fabsf(nx - x) / dt;
        x = nx;
        vy = limit(vy + 2650 * dt, -1300, 1580);
        float ny = y + vy * dt;
        grounded = false;
        for (auto b : blocks)
            if (overlap(b)) {
                if (y <= b.y && ny >= b.y) {
                    ny = b.y;
                    grounded = true;
                }
                if (!b.ledge && y - tall >= b.y + b.h && ny - tall < b.y + b.h) {
                    ny = b.y + b.h + tall;
                    vy = 0;
                }
            }
        y = ny;
        impact = approach(impact, 0, dt * 5.4f);
        if (grounded) {
            if (!was) {
                phase = phase < .25f || phase >= .75f ? 0 : .5f;
                impact = 1;
                force = limit(vy / 1220, .3f, 1);
                ++landings;
            }
            vy = 0;
            if (buffer)
                launch();
        }
        if (grace && !grounded)
            --grace;
        if (buffer)
            --buffer;
        time += dt;
        stride = approach(stride, limit(speed / 205, 0, 1), dt * 9);
        sprint = approach(sprint, limit((speed - 270) / 290, 0, 1), dt * 7);
        if (grounded)
            phase = fmodf(phase + speed * dt / mix(178, 310, sprint), 1.f);
        air = approach(air, grounded ? 0 : 1, dt * 10);
        fall = approach(fall, limit((vy + 270) / 600, 0, 1), dt * 6);
        spring(wind, windV, speed / 600 + limit(vy / 1700, -.3f, .8f), 15);
        spring(lag, lagV, wind, 12);
        float look = limit(x - width * .5f + vx * .30f, -148, room - width + 148);
        cam = mix(cam, look, .043f);
        camY = mix(camY, limit((y - 900) * .64f, -460, 0), .032f);
        // Reserve a landing margin when dropping past several ledges.
        float floorLimit = y - 1000;
        if (camY < floorLimit + 80) {
            float s = limit((camY - floorLimit + 80) / 160, 0, 1);
            camY = floorLimit + 80 * s * s;
        }
    }
};
inline float stickAxis(float value) {
    float u = limit((fabsf(value) - .16f) / .8f, 0, 1);
    return value < 0 ? -u : u;
}
