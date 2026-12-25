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
    float force = 0, phase = .66f, time = 0, stride = 0, sprint = 0, air = 0, fall = 0, impact = 0, wind = 0,
          windV = 0;
    float lag = 0, lagV = 0;
    int launches = 0, landings = 0;
    struct Foot {
        float offset, lift = 0, pitch = 0, plantedX = 0;
        bool planted = false;
    } feet[2] = {{-17}, {16}};
    struct Dust {
        float x, y, vx, vy, life, duration, radius;
    };
    Dust dust[48]{};
    unsigned seed = 719, emitted = 0;
    float lean = 0, leanV = 0, brace = 0, rise = 0, apex = 0;
    float followX = -148, followY = 0, lookAhead = 0;
    static float ease(float u) {
        u = limit(u, 0, 1);
        return u * u * (3 - 2 * u);
    }
    float randomUnit() {
        seed = 1664525 * seed + 1013904223;
        return float(seed >> 16) / 65536;
    }
    void scatter(float origin, int n, float power, bool landing) {
        for (int i = 0; i < n; i++) {
            float side = landing ? (i % 2 ? 1.f : -1.f) : -float(face);
            float duration = .18f + .22f * randomUnit();
            float v = power * (70 + 145 * randomUnit());
            dust[emitted++ % 48] = {origin + side * (4 + 23 * randomUnit()),
                                    y - 2,
                                    side * v,
                                    -power * (44 + 138 * randomUnit()),
                                    duration,
                                    duration,
                                    1.5f + 3.1f * randomUnit()};
        }
    }
    void animate(float speed, float oldVelocity, int previousFace, bool landed) {
        for (auto &p : dust)
            if (p.life > 0) {
                p.life -= dt;
                p.vx *= .975f;
                p.vy += dt * 250;
                p.x += p.vx * dt;
                p.y += p.vy * dt;
            }
        if (landed)
            scatter(x, 6 + int(9 * force), .55f + .65f * force, true);
        if (face != previousFace) {
            wind *= -.50f;
            lag *= -.50f;
            windV = lagV = 0;
            lean = -lean;
            leanV = 0;
            phase = .66f;
            for (auto &f : feet) {
                f.planted = false;
                f.offset = -f.offset;
            }
        }
        float accel = limit((vx - oldVelocity) * face / (dt * 5200), -1, 1);
        spring(lean, leanV, accel * (grounded ? 1.f : .38f), 24);
        spring(wind, windV, speed / 600 + limit(vy / 1600, -.45f, .9f) + .28f * accel, 16);
        spring(lag, lagV, wind, 11);
        stride = approach(stride, limit(speed / 160, 0, 1), dt * 10);
        sprint = approach(sprint, ease((speed - 250) / 325), dt * 8);
        air = approach(air, grounded ? 0 : 1, dt * 10);
        // Project onto the first reachable top within the next 105 ms.
        float eta = .105f;
        if (!grounded && vy > 0)
            for (auto b : blocks)
                if (b.y >= y) {
                    float t = (sqrtf(vy * vy + 5300 * (b.y - y)) - vy) / 2650;
                    float nextX = x + t * vx;
                    if (t < eta && nextX + half > b.x && nextX - half < b.x + b.w)
                        eta = t;
                }
        brace = grounded ? 0 : ease(1 - eta / .105f);
        if (!grounded) {
            rise = ease((-vy - 45) / 425);
            fall = ease((vy - 45) / 425);
            apex = 1 - rise - fall;
        }
        float period = mix(42, 164, stride) + 120 * sprint, stance = mix(.5f, .34f, sprint);
        if (landed)
            phase = .5f;
        if (grounded && speed > 0)
            phase = fmodf(phase + speed * dt / period, 1.f);
        if (stride == 0 && grounded)
            phase = .66f;
        for (int j = 0; j < 2; j++) {
            auto &f = feet[j];
            float home = j ? 16 : -17;
            float ph = fmodf(phase + .5f * j, 1);
            float reach = period * stance * .5f;
            float swing = limit((ph - stance) / (1 - stance), 0, 1);
            float t = ease((swing - .07f) / .84f);
            float travel =
                ph < stance ? reach - period * ph : mix(-reach, reach, t) - 6 * sinf(2 * pi * swing);
            float lift = sinf(pi * swing) * (1 + .34f * sinf(2 * pi * swing));
            float toe = .85f * sinf(pi * swing) * (.85f - swing);
            float target = mix(home, travel, stride);
            float up = lift * mix(18, 38, sprint) * stride;
            float pitch = toe * stride;
            float contact = mix(home, j ? 39.f : -33.f, stride);
            if (!grounded) {
                float forward = j ? 1.f : -1.f;
                float jumpX = j ? (40 * rise + 30 * apex + 20 * fall) : (-40 * rise - 49 * apex - 35 * fall);
                float jumpY = j ? (40 * rise + 27 * apex + 5 * fall) : (16 * rise + 41 * apex + 24 * fall);
                float u = ease(air);
                target = mix(f.offset, mix(jumpX, contact, brace), u);
                up = mix(f.lift, jumpY * (1 - brace), u);
                pitch = mix(f.pitch, (.40f - .26f * forward + .22f * rise) * (1 - brace), u);
            }
            bool support = grounded && ph < stance && speed > 0;
            if (support) {
                if (!f.planted) {
                    f.plantedX = x + face * (landed ? contact : limit(target, f.offset - 9, f.offset + 9));
                    if (speed > 380 && !landed)
                        scatter(f.plantedX, 4, .76f, false);
                }
                f.offset = (f.plantedX - x) * face;
                f.lift = f.pitch = 0;
            } else {
                // Short settling step for braking; no phase change while stopped.
                float dx = target - f.offset;
                if (grounded && speed < 110 && fabsf(dx) > 4)
                    up = limit(fabsf(dx) * .43f, 0, 10);
                f.offset = approach(f.offset, target, dt * 1110);
                f.lift = approach(f.lift, up, dt * 610);
                f.pitch = approach(f.pitch, pitch, dt * 10);
            }
            f.planted = support;
        }
        // Filter the lead separately so braking does not snap the view backwards.
        lookAhead = mix(lookAhead, vx * .32f, .041f);
        followX = mix(followX, limit(x - width * .5f + lookAhead, -148, room - width + 148), .092f);
        cam = mix(cam, followX, .076f);
        float predicted = y + limit(vy * .116f, 0, 170);
        if (vy > 0)
            for (auto b : blocks)
                if (b.y >= y && b.y < predicted) {
                    float px = x + vx * (b.y - y) / vy;
                    if (px + half > b.x && px - half < b.x + b.w)
                        predicted = b.y;
                }
        followY = mix(followY, limit((predicted - 900) * .66f, -460, 0), .082f);
        camY = mix(camY, followY, .082f);
        float bound = y - 1000;
        if (camY < bound + 64) {
            float s = limit((camY - bound + 64) / 128, 0, 1);
            camY = bound + 64 * s * s;
        }
    }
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
        float oldVelocity = vx;
        int previousFace = face;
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
        animate(speed, oldVelocity, previousFace, !was && grounded);
    }
};
inline float stickAxis(float value) {
    float u = limit((fabsf(value) - .16f) / .8f, 0, 1);
    return value < 0 ? -u : u;
}
