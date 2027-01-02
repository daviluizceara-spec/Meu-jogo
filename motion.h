#pragma once
#include <math.h>
#include <initializer_list>
#include "abilities.h"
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
constexpr Block vaultBlocks[] = {
    {0, 900, 2760, 500, false}, {-200, -1200, 200, 2100, false}, {2760, -1200, 200, 2100, false}};
struct Input {
    float axis;
    bool jump;
    bool tap;
    bool dash = false, hurt = false, heal = false, down = false;
    bool attackHeld = false, evade = false;
    float evadeVelocity = 0;
    bool rope=false, up=false, swinging=false;
};
struct Locomotion {
    int speed=600, groundAccel=7800, groundBrake=9200, groundTurn=12000;
    int airAccel=7600, airBrake=4800, airTurn=10000;
    int jumpSpeed=1250, jumpCut=565, gravityUp=2600, gravityDown=3030, fallSpeed=1580;
    int coyote=12, jumpBuffer=14, corner=22;
    int cameraLead=228, cameraFollow=15, cameraDrop=20;
};
struct Tuning {
    Locomotion movement;
    int rush = 1800, flight = 1650, slide = 185, kick = 1120, recoil = 650;
};
struct Motion {
    // Feet are the pivot. Vertical coordinates increase downwards.
    static constexpr float half = 47, tall = 272;
    float x = 455, y = 900, vx = 0, vy = 0, cam = -148, camY = 0;
    bool arena = false, sanctum = false;
    struct Layout {
        int count;
        const Block *base = blocks;
        const Block *begin() const { return base; }
        const Block *end() const { return base + count; }
    };
    Layout terrain{0};
    int site = -1, flags = 0;
    Abilities::Mask powers = Abilities::moves;
    bool knows(Abilities::Mask power) const {return (powers & power) == power;}
    int mapW = 0, mapH = 0;
    static constexpr int viewW = 2880, viewH = 1620;
    int cameraW=viewW,cameraH=viewH;
    void followMap(bool snap,const Locomotion &tune={}) {
        float tx=x-cameraW*.5f+lookAhead;
        float ty=y-cameraH*(cameraH==viewH?.61f:.85f);
        if(!snap){
            tx=cam+softZone(tx-cam,34);
            ty=camY+softZone(ty+fallLead()-camY,grounded?36:82);
        }else ty+=fallLead();
        tx=limit(tx,0,fmaxf(0,mapW-cameraW));
        ty=limit(ty,0,fmaxf(0,mapH-cameraH));
        cam=followX=snap?tx:mix(cam,tx,tune.cameraFollow*.01f);
        camY=followY=snap?ty:mix(camY,ty,(vy>0?tune.cameraDrop:tune.cameraFollow)*.01f);
    }
    static float softZone(float delta,float radius) {
        return delta-limit(delta,-radius,radius);
    }
    float fallLead() const {
        if(vy<=0) return limit(vy*.065f,-82,0);
        float lead=limit(vy*.205f,0,300);
        for(auto b:layout()){
            float drop=b.y-y;
            if(drop<0 || drop>=lead) continue;
            float at=x+vx*drop/vy;
            if(at+half>b.x && at-half<b.x+b.w)lead=drop;
        }
        return lead;
    }
    bool clearLine(float ax, float ay, float bx, float by) const {
        if (!mapW)
            return true;
        for (auto b : layout()) {
            if (b.ledge)
                continue;
            float lo = 0, hi = 1;
            auto clip = [&](float a, float d, float low, float high) {
                if (fabsf(d) < .001f)
                    return a >= low && a <= high;
                float u = (low - a) / d, v = (high - a) / d;
                lo = fmaxf(lo, fminf(u, v));
                hi = fminf(hi, fmaxf(u, v));
                return lo <= hi;
            };
            if (clip(ax, bx - ax, b.x, b.x + b.w) && clip(ay, by - ay, b.y, b.y + b.h))
                return false;
        }
        return true;
    }
    Layout layout() const {
        if (terrain.count)
            return terrain;
        if (sanctum)
            return {3, vaultBlocks};
        return {arena ? 3 : int(sizeof(blocks) / sizeof(Block))};
    }
    bool grounded = true, held = false;
    int face = 1, grace = 0, buffer = 0;
    float force = 0, phase = .66f, time = 0, stride = 0, sprint = 0, air = 0, fall = 0, impact = 0, wind = 0,
          windV = 0;
    float lag = 0, lagV = 0;
    int takeoff = 0;
    int burst = 0, cooldown = 0, wall = 0, kickAge = 0, stun = 0, immunity = 0;
    float focus = 0, collapse = 0;
    float hitX = 0, hitY = 0, kickX = 0, kickY = 0;
    int lastWall = 0, wallGrace = 0, dashFace = 1, dashBuffer = 0;
    bool twinDash = false, secondUsed = false, swift = false;
    bool airUsed = false, airDash = false, started = false, kicked = false, struck = false;
    float dashPose = 0, wallPose = 0, kickPose = 0, hurtPose = 0, surge = 0;
    struct Echo {
        float x, y;
        int face, life;
        bool air;
    };
    Echo echoes[9]{};
    unsigned nextEcho = 0;
    float airControl=1, ropeControl=1, landRecovery=1;
    int recoilTicks=26;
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
    void animate(float speed, float oldVelocity, int previousFace, bool landed,
                 float direction,const Locomotion &tune) {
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
        spring(wind, windV, fminf(speed / 600, 1.65f) + limit(vy / 1600, -.45f, .9f) + .28f * accel, 16);
        spring(lag, lagV, wind, 11);
        stride = approach(stride, limit(speed / 160, 0, 1), dt * 10);
        sprint = approach(sprint, ease((speed - 250) / 325), dt * 8);
        air = approach(air, grounded ? 0 : 1, dt * 10);
        // Project onto the first reachable top within the next 105 ms.
        float eta = .105f;
        if (!grounded && vy > 0)
            for (auto b : layout())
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
            if (burst) {
                target = j ? 14 : -47;
                up = j ? (airDash ? 44 : 24) : (airDash ? 19 : 4);
                pitch = j ? -.45f : .86f;
            } else if (wall) {
                target = j ? 43 : 39;
                up = (j ? 49 : 17) + 5 * sinf(time * 12 + j * pi);
                pitch = -.76f;
            } else if (kickAge) {
                target = mix(target, j ? 34 : -54, kickPose);
                up = mix(up, j ? 47 : 11, kickPose);
            } else if (stun) {
                target = j ? 35 : -4;
                up = j ? 10 : 34;
                pitch = j ? -.5f : .35f;
            }
            bool support = !burst && grounded && ph < stance && speed > 0;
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
        float lead=limit(vx/tune.speed,-1,1)*.76f+direction*.24f;
        lookAhead=mix(lookAhead,lead*tune.cameraLead,.086f);
        if (mapW) {
            followMap(false,tune);
            return;
        }
        followX = mix(followX, limit(x - width * .5f + lookAhead, -148, room - width + 148), .092f);
        cam = mix(cam, followX, .076f);
        float predicted = y + limit(vy * .116f, 0, 170);
        if (vy > 0)
            for (auto b : layout())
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
    static bool overlaps(float at,const Block &b) {return at+half>b.x && at-half<b.x+b.w;}
    bool overlap(const Block &b) const { return overlaps(x,b); }
    float sweepX(float target) const {
        for(auto b:layout()){
            if(b.ledge || y<=b.y || y-tall>=b.y+b.h) continue;
            if(x+half<=b.x && target+half>b.x) target=b.x-half;
            if(x-half>=b.x+b.w && target-half<b.x+b.w) target=b.x+b.w+half;
        }
        return target;
    }
    float ceiling(float at,float target) const {
        for(auto b:layout()){
            if(!b.ledge && overlaps(at,b) && y-tall>=b.y+b.h)
                target=fmaxf(target,b.y+b.h+tall);
        }
        return target;
    }
    bool clearCorner(float ny,int reach,float direction) {
        // Try only the edges of the solids reached in this tick. Both legs
        // of the correction are swept, so an adjoining block still stops it.
        float best=reach+.01f, chosen=x;
        const int prefer=fabsf(direction)>.08f?(direction>0?1:-1):face;
        for(auto b:layout()){
            if(b.ledge || !overlap(b) || y-tall<b.y+b.h || ny-tall>=b.y+b.h) continue;
            for(int side:{prefer,-prefer}){
                float edge=side<0?b.x-half:b.x+b.w+half;
                float distance=fabsf(edge-x);
                if(distance<=reach && distance<best && sweepX(edge)==edge && ceiling(edge,ny)==ny){
                    chosen=edge;
                    best=distance;
                }
            }
        }
        if(chosen==x) return false;
        x=chosen;
        return true;
    }
    void launch(int speed) {
        takeoff = 6;
        grounded = false;
        vy = -speed;
        grace = buffer = 0;
        impact = 0;
        ++launches;
    }
    static void spring(float &a, float &v, float target, float f) {
        v += ((target - a) * f * f - 1.55f * f * v) * dt;
        a += v * dt;
    }
    // Only solid vertical faces provide support. One-way platforms never catch the player.
    int beside() const {
        for (auto b : layout())
            if (!b.ledge && y > b.y && y - tall < b.y + b.h) {
                if (fabsf(x + half - b.x) < .01f)
                    return 1;
                if (fabsf(x - half - b.x - b.w) < .01f)
                    return -1;
            }
        return 0;
    }
    void recoil(int direction, const Tuning &tune) {
        struck = true;
        hitX = x;
        hitY = y;
        burst = kickAge = buffer = dashBuffer = wallGrace = grace = 0;
        stun = recoilTicks;
        immunity = 82;
        vx = direction * tune.recoil;
        wall = 0;
        vy = -fminf(410, sqrtf(5300 * fmaxf(0, y - 85)));
        grounded = false;
    }
    void step(Input input, const Tuning &tune = {}) {
        const auto &feel=tune.movement;
        const bool was = grounded;
        float oldVelocity = vx;
        int previousFace = face;
        started = kicked = struck = false;
        if (takeoff)
            --takeoff;
        for (auto &e : echoes)
            if (e.life)
                --e.life;
        if (cooldown)
            --cooldown;
        if (immunity)
            --immunity;
        if (stun)
            --stun;
        if (kickAge)
            --kickAge;
        if (wallGrace)
            --wallGrace;
        if (burst > 0 && --burst == 0)
            vx = dashFace * 480;
        if (input.hurt && !immunity)
            recoil(-face, tune);
        if (!knows(Abilities::Dash)) {
            input.dash = false;
            dashBuffer = burst = 0;
        }
        if (input.dash) dashBuffer = 10;
        if (!knows(Abilities::Wall)) wallGrace = 0;
        if (input.tap || (input.jump && !held))
            buffer = feel.jumpBuffer;
        held = input.jump;
        int side = beside();
        if (knows(Abilities::Wall) && !grounded && side && !kickAge && !stun && input.axis * side > .15f) {
            wallGrace = 8;
            lastWall = side;
        }
        if (grounded)
            grace = feel.coyote;
        if (!stun && buffer && (grounded || grace || wallGrace)) {
            if (burst) {
                vx = dashFace * 480;
                burst = 0;
            }
            bool push = !grounded && !grace;
            launch(feel.jumpSpeed);
            if (push) {
                kicked = true;
                kickX = x + lastWall * half;
                kickY = y;
                kickAge = 32;
                vx = -lastWall * 710;
                vy = -fminf(tune.kick, sqrtf(5300 * fmaxf(0, y - 85)));
            }
            wallGrace = 0;
        }
        if (!input.swinging && !stun && !kickAge && !held && vy < -feel.jumpCut)
            vy = -feel.jumpCut;
        if (!stun && !cooldown && !takeoff && dashBuffer && (grounded || !airUsed || (twinDash && !secondUsed))) {
            dashFace = fabsf(input.axis) > .15f ? (input.axis > 0 ? 1 : -1) : face;
            if (side != dashFace) {
                burst = 20;
                cooldown = swift ? 29 : 39;
                dashBuffer = kickAge = wallGrace = 0;
                airDash = !grounded;
                if (airDash) {
                    secondUsed = airUsed;
                    airUsed = true;
                }
                started = true;
            }
        }
        if (stun) {
            vx = approach(vx, 0, dt * 1850);
        } else if (burst) {
            float u = (20 - burst) / 19.f;
            vx = dashFace * (airDash ? tune.flight : tune.rush) * (1.16f - .67f * ease((u - .45f) / .55f));
            vy = 0;
        } else if (input.evadeVelocity) {
            vx = input.evadeVelocity;
        } else if(input.swinging) {
            vx=limit(vx+input.axis*1620*dt*ropeControl,-1440,1440);
        } else if (kickAge <= 18) {
            float aim = input.axis * feel.speed;
            float accel = aim*vx<0 ? (grounded?feel.groundTurn:feel.airTurn)
                         : aim==0 ? (grounded?feel.groundBrake:feel.airBrake)
                                  : (grounded?feel.groundAccel:feel.airAccel);
            vx = approach(vx, aim, accel * dt * (grounded?1.f:airControl));
        }
        if (!stun && fabsf(vx) > 5)
            face = vx > 0 ? 1 : -1;
        float oldX=x, target=x+vx*dt;
        x=sweepX(target);
        if(x!=target) vx=0;
        float speed=fabsf(x-oldX)/dt;
        side = beside();
        if (side && burst && !vx)
            burst = 0;
        wall = (!input.swinging && knows(Abilities::Wall) && !stun && !grounded && side && input.axis * side > .15f && vy >= 0) ? side : 0;
        if (!burst){
            float gravity=stun||kickAge?2650.f:vy<0?feel.gravityUp:feel.gravityDown;
            vy=limit(vy+gravity*dt,-fmaxf(1300,feel.jumpSpeed),stun||kickAge?1580:feel.fallSpeed);
        }
        if (wall) {
            face = wall;
            vy = fminf(vy, tune.slide);
            wallGrace = 8;
            lastWall = wall;
        }
        float ny=y+vy*dt;
        grounded=false;
        if(vy<0){
            float blocked=ceiling(x,ny);
            if(blocked!=ny && (stun || kickAge || !feel.corner || !clearCorner(ny,feel.corner,input.axis))){
                ny=blocked;
                vy=0;
            }
        }else{
            for(auto b:layout()) if(overlap(b) && y<=b.y && ny>=b.y){
                ny=b.y;
                grounded=true;
            }
        }
        y = ny;
        impact = approach(impact, 0, dt * 5.4f);
        if (grounded) {
            secondUsed = airUsed = false;
            wall = wallGrace = kickAge = 0;
            if (!was) {

                impact = 1;
                force = limit(vy / 1220, .3f, 1);
                ++landings;
            }
            vy = 0;
            if (buffer && !stun)
                launch(feel.jumpSpeed);
        }
        if (grace && !grounded)
            --grace;
        if (buffer)
            --buffer;
        if (dashBuffer)
            --dashBuffer;
        if (burst && burst % 2 == 0)
            echoes[nextEcho++ % 9] = {x, y, face, 18, airDash};
        dashPose = approach(dashPose, burst ? 1 : 0, burst ? .21f : .085f);
        surge = burst ? sinf(pi * (20 - burst) / 20.f) : 0;
        wallPose = approach(wallPose, wall ? 1 : 0, wall ? .14f : .18f);
        kickPose = ease((32 - kickAge) / 5.f) * ease(kickAge / 22.f);
        hurtPose = ease((recoilTicks - stun) / 4.f) * ease(stun / 18.f);
        time += dt;
        animate(speed, oldVelocity, previousFace, !was && grounded, input.axis, feel);
    }
};
inline float stickAxis(float value) {
    float u = limit((fabsf(value) - .16f) / .8f, 0, 1);
    return value < 0 ? -u : u;
}
