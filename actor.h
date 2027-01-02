#pragma once
#include "motion.h"
#include "combat.h"
#include "data.h"
#include "hero_animation.h"
#include <memory>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
struct Vec {
    float x, y;
};
struct Joint {
    float c, s;
    Vec pivot, point;
    Joint(float a, Vec p, Vec q) : c(cosf(a)), s(sinf(a)), pivot(p), point(q) {}
    Vec at(float x, float y) const {
        x -= pivot.x;
        y -= pivot.y;
        return {point.x + x * c - y * s, point.y + y * c + x * s};
    }
};
// Premultiplied bilinear filtering without a floating point texture buffer.
inline unsigned blend2(unsigned a, unsigned b, unsigned f) {
    const unsigned mask = 0xff00ff;
    unsigned lo = (a & mask) * (256 - f) + (b & mask) * f;
    unsigned hi = ((a >> 8) & mask) * (256 - f) + ((b >> 8) & mask) * f;
    return ((lo >> 8) & mask) | (hi & 0xff00ff00);
}
struct Piece {
    int l, t, w, h;
    unsigned *pixels = nullptr;
    int pitch = 0;
    bool ownsPixels = true;
    ~Piece() { if (ownsPixels) free(pixels); }
    template<class Reader> bool read(Reader &f) {
        int v[4];
        if (!f.read(v, sizeof v))
            return false;
        l = v[0];
        t = v[1];
        w = v[2];
        h = v[3];
        if (w < 2 || w > 320 || h < 2 || h > 320 || l < -1 || t < -1 || l > 315 || t > 315)
            return false;
        pitch = w;
        pixels = (unsigned *)malloc(w * h * 4);
        return pixels && f.read(pixels, w * h * 4);
    }
    float zoom = 1;
    bool cool = false;
    unsigned ambient = 0xffffff;
    // Project the wing span about its hinge, keeping the head and body rigid.
    float span = 1, dissolve = 0;
    int opacity = 256, light = 0;
    unsigned sample(float u, float v, int y0, int y1) const {
        if (u < 0 || u >= w - 1 || v < y0 - t || v >= y1 - t || v >= h - 1)
            return 0;
        auto p = pixels + int(v) * pitch + int(u);
        unsigned f = int(u * 256) & 255, g = int(v * 256) & 255;
        return blend2(blend2(p[0], p[1], f), blend2(p[pitch], p[pitch + 1], f), g);
    }
    template <bool supersample = true>
    void paint(unsigned *fb, const Joint &bone, int face, int top = 0, int bottom = 320, int shade = 256, int floor = height) {
        int y0 = top > t ? top : t, y1 = bottom < t + h ? bottom : t + h;
        float xmin = 1e5, ymin = 1e5, xmax = -1e5, ymax = -1e5;
        for (int i = 0; i < 4; ++i) {
            float edge = i & 1 ? l : l + w;
            Vec p = bone.at(mix(bone.pivot.x, edge, span), i & 2 ? y0 : y1);
            p.x *= zoom;
            p.y *= zoom;
            if (p.x < xmin)
                xmin = p.x;
            if (p.y < ymin)
                ymin = p.y;
            if (p.x > xmax)
                xmax = p.x;
            if (p.y > ymax)
                ymax = p.y;
        }
        int first = int(floorf(xmin));
        for (int y = int(ymin); y <= ymax; ++y) {
            if (y < 0 || y >= floor)
                continue;
            float dx = first / zoom - bone.point.x, dy = y / zoom - bone.point.y;
            float u = bone.pivot.x + (dx * bone.c + dy * bone.s) / span - l;
            float v = bone.pivot.y - dx * bone.s + dy * bone.c - t;
            for (int x = first; x <= xmax; x++, u += bone.c / (zoom * span), v -= bone.s / zoom) {
                int sx = x * face;
                if (sx < 0 || sx >= width)
                    continue;
                unsigned color;
                if (!supersample || zoom == 1)
                    color = sample(u, v, y0, y1);
                else {
                    // Four filtered source samples keep the fine sword and mask edges stable.
                    const float d = .36f;
                    color =
                        blend2(blend2(sample(u - d, v - d, y0, y1), sample(u + d, v - d, y0, y1), 128),
                               blend2(sample(u - d, v + d, y0, y1), sample(u + d, v + d, y0, y1), 128), 128);
                }
                if (!color)
                    continue;
                unsigned &dst = fb[y * width + sx];
                if (dissolve > 0) {
                    // The glow travels from the wing tips into the thorax in small facets.
                    unsigned grain = unsigned(int(u) / 4) * 312871u + unsigned(int(v) / 4) * 7789u;
                    grain = (grain ^ (grain >> 5)) * 2654435761u;
                    float boundary = .60f * (1 - u / w) + .4f * float(grain >> 16) / 65536;
                    if (boundary < dissolve)
                        continue;
                    if (boundary < dissolve + .055f)
                        color = blend2(0, 0xffffc572, color >> 24);
                }
                if (opacity < 256)
                    color = blend2(0, color, opacity);
                unsigned a = color >> 24;
                if (cool)
                    color = blend2(color, blend2(0, 0xff6697bd, a), 19);
                if (ambient!=0xffffff) {
                    unsigned b=(color&255)*((ambient&255)+1)>>8;
                    unsigned g=((color>>8&255)*((ambient>>8&255)+1))&0xff00;
                    unsigned r=(((color>>16&255)*((ambient>>16&255)+1))&0xff00)<<8;
                    color=(color&0xff000000u)|r|g|b;
                }
                if (light)
                    color = blend2(color, a * 0x01010101u, light);
                if (shade != 256)
                    color = blend2(0, color, shade);
                dst = 0xff000000 | ((color & 0xffffff) + (blend2(dst, 0, a) & 0xffffff));
            }
        }
    }
};
struct Skeleton {
    float tilt, hip, elbow;
    Joint trunk, arm;
};
inline Skeleton stance(const Motion &m, const Action &cut, float x, float y) {
    float a = Motion::ease(m.air), run = m.sprint, step = m.stride * (1 - a);
    float wave = 2 * pi * m.phase, breath = cosf(m.time * 2 * pi / 2.5f);
    float age = 1 - m.impact;
    float squash = m.force * Motion::ease(age / .28f) * (1 - Motion::ease((age - .28f) / .72f));
    float rising = m.rise * a, falling = m.fall * a, apex = m.apex * a;
    float bob = step * (mix(6, 8, run) + mix(3, 7, run) * cosf(2 * wave - 1.9f));
    float tilt = .155f * run + .041f * m.stride + .095f * squash + .119f * m.lean + .041f * rising -
                 .075f * apex - .143f * falling + .058f * m.brace;
    float hip =
        y - 72 + bob + 16 * squash + 2 * (breath - 1) * (1 - step) + 5 * apex + 4 * rising - 2 * m.brace;
    const auto gesture = cut.gesture();
    float w = cut.weight();
    tilt = tilt * (1 - .62f * w) + cut.lean();
    hip += cut.dip();
    float drive = cut.weight() * (cut.kind == Cut::Up ? mix(6, -3, cut.sweep()) : mix(-9, 14, cut.sweep()));
    // Blend each action into the gait before solving the legs. The mask stays rigid.
    float dash = m.dashPose, wall = m.wallPose, kick = m.kickPose, hurt = m.hurtPose;
    float waveBack = sinf(m.stun * pi / 26.f);
    tilt = mix(tilt, (m.airDash ? .51f : .42f) + .28f * m.surge, dash);
    hip = mix(hip, y - (m.airDash ? 65 : 51) + 7 * m.surge, dash);
    drive += dash * (11 + 9 * m.surge);
    tilt = mix(tilt, -.12f + .05f * sinf(m.time * 10), wall);
    drive -= wall * 13;
    hip = mix(hip, y - 58 + 4 * cosf(m.time * 11), wall);
    tilt = mix(tilt, .37f - .52f * kick, kick);
    drive += kick * 9;
    tilt = mix(tilt, -.57f + .42f * waveBack, hurt);
    hip += hurt * (13 * waveBack - 5);
    drive -= hurt * 16;
    float bow = Motion::ease(m.focus), down = Motion::ease(m.collapse);
    tilt = mix(tilt, .27f, bow);
    tilt = mix(tilt, .68f, down);
    hip += 24 * bow + 40 * down;
    drive -= 11 * bow + 20 * down;
    Joint contact(tilt, {164, 234}, {x + drive, hip});
    float baseTilt=tilt;
    tilt += gesture.spine;
    hip += gesture.hipY;
    Joint trunk(tilt, {164, 234}, {x + drive + gesture.hipX, hip});
    float rest = baseTilt - .29f * run - .045f * step - .125f * rising - .20f * apex - .07f * falling -
                 .11f * m.lean + .085f * step * sinf(wave) - .29f * squash;
    rest = mix(rest, -1.28f + .58f * m.surge, dash);
    rest = mix(rest, .55f + .06f * sinf(m.time * 10), wall);
    rest = mix(rest, -1.78f * kick, kick);
    rest = mix(rest, -1.6f + .93f * waveBack, hurt);
    rest = mix(rest, -1.52f, bow);
    rest = mix(rest, -.40f, down);
    const float pivot=157 + (cut.kind == Cut::Up ? 11.f : 0.f) * w;
    float expressive=1;
    if(cut.kind!=Cut::None && cut.style()<Attacks::Return && cut.rebound<=1) {
        const auto &phase=cut.timing();
        const float blend=Attacks::contactBlend;
        expressive=1-Motion::ease((cut.tick-phase.first+blend)/blend) *
                     (1-Motion::ease((cut.tick-phase.last)/blend));
    }
    Vec anchor=contact.at(pivot,173), marked=trunk.at(pivot + gesture.handX,173 + gesture.handY);
    return {tilt, hip, gesture.elbow, trunk,
            Joint(mix(rest,cut.angle(),w) + gesture.sword * expressive, {157,173},
                  {mix(anchor.x,marked.x,expressive),mix(anchor.y,marked.y,expressive)})};
}
inline Joint forearm(Joint upper,float bend) {
    if (fabsf(bend)<.009f) return upper;
    constexpr Vec pivot{151,190};
    return Joint(atan2f(upper.s,upper.c)+bend,pivot,upper.at(pivot.x,pivot.y));
}
inline Blade weapon(const Motion &m, const Action &cut) {
    auto pose = stance(m, cut, m.x * cut.direction, m.y);
    auto arm = forearm(pose.arm,pose.elbow);
    const float scale = Attacks::visualScale(m.site);
    auto world = [&](Vec p) {
        return Point2{mix(m.x,p.x * cut.direction,scale), mix(m.y,p.y,scale)};
    };
    return {world(arm.at(166,222)), world(arm.at(257,296))};
}
inline void Combat::step(Motion &m, Input input, Cut request, EncounterHook isolated, void *context) {
    using CombatFeedback::Cue;
    ++feedback.clock;
    if (shakeLife)
        --shakeLife;
    if (!life.alive()) {
        lab.energyDelta = 0;
        if (freeze) {
            --freeze;
            return;
        }
        life.tick();
        if (life.fallen < 180)
            ++life.fallen;
        m.step({}, lab);
        m.focus = approach(m.focus, 0, .1f);
        m.collapse = approach(m.collapse, m.grounded ? 1.f : 0.f, 1.f / 42);
        return;
    }
    if (life.maximum != lab.capacity) {
        life.maximum = life.hp = lab.capacity;
        life.wound = life.bloom = 0;
    }
    life.add(lab.energyDelta);
    lab.energyDelta = 0;
    if (m.sanctum && boss.locked()) {
        input = {};
        request = Cut::None;
        clearIntents();
        dodgeAge = 0;
    }
    const bool advancedBlade = m.knows(Abilities::Vertical);
    const bool advancedStep = m.knows(Abilities::Dash);
    if ((request == Cut::Up || request == Cut::Down) && !advancedBlade) request = Cut::Across;
    const int aim = fabsf(input.axis) > .3f ? (input.axis > 0 ? 1 : -1) : m.face;
    if (advancedStep && input.evade) dodgeQueued = Attacks::inputWindow;
    if (advancedStep && input.dash) dashQueued = Attacks::inputWindow;
    if (request != Cut::None) {
        pending = request;
        pendingFace = aim;
        pendingCharge = false;
        queue = Attacks::inputWindow;
        charging = advancedBlade && m.grounded && !m.stun && !m.burst &&
                   !evading() && !dodgeQueued && request == Cut::Across && input.attackHeld;
        chargeTicks = 0;
        chargeCue = false;
    }
    if (charging) {
        if (!m.grounded || m.stun || m.burst || evading() || input.dash || input.evade ||
            input.heal || input.jump || input.tap) {
            charging = false;
            chargeTicks = 0;
        } else if (!input.attackHeld) {
            if (chargeTicks >= Attacks::chargeHold) {
                pending = Cut::Across;
                pendingFace = aim;
                pendingCharge = true;
                queue = Attacks::inputWindow;
            }
            charging = false;
            chargeTicks = 0;
        } else if (!freeze && chargeTicks < Attacks::chargeHold) {
            ++chargeTicks;
        }
    }
    if (freeze) {
        --freeze;
        hurtQueued |= input.hurt;
        jumpQueued |= input.tap || (input.jump && !m.held);
        return;
    }
    life.tick();
    if (evadeFlash) --evadeFlash;
    if (flash)
        --flash;
    for (auto &t : targets)
        if (t.flash)
            --t.flash;
    for (auto &s : sparks)
        if (s.age > 0) {
            --s.age;
            s.x += s.vx * dt;
            s.y += s.vy * dt;
            s.vx *= .965f;
            s.vy = s.vy * .97f + 6;
        }
    if (dodgeCooldown) --dodgeCooldown;
    if (riposte) --riposte;
    if (comboTime && !--comboTime) groundCombo = 0;
    if (action.kind != Cut::None) {
        if (action.rebound) ++action.rebound;
        if (++action.tick >= action.duration()) {
            action = {};
            trail.clear();
        }
    }
    if (dodgeAge && ++dodgeAge > Attacks::dodgeLength) dodgeAge = 0;
    if (dodgeQueued && advancedStep && !dodgeCooldown && !m.burst && !m.stun && m.grounded && action.canCancel()) {
        dodgeFace = aim;
        dodgeAge = 1;
        dodgeCooldown = Attacks::dodgeCooldown;
        feedback.push({Cue::dodge_start,{m.x-21*dodgeFace,m.y-100},0,1,dodgeFace});
        perfect = false;
        action = {};
        trail.clear();
        clearIntents();
    }
    if (dodgeQueued) --dodgeQueued;
    if (evading() && dodgeAge < 16) {
        input.evadeVelocity = dodgeFace * mix(880,420,Motion::ease((dodgeAge-2)/14.f));
        m.buffer = m.dashBuffer = 0;
        jumpQueued |= input.tap || (input.jump && !m.held);
        input.tap = false;
        m.held = input.jump;
    } else {
        input.tap |= jumpQueued;
        jumpQueued = false;
    }
    if (!action.canCancel()) m.dashBuffer = 0;
    input.dash = dashQueued && advancedStep && !evading() && action.canCancel();
    if (dashQueued && (input.dash || !advancedStep || evading())) dashQueued = 0;
    if (dashQueued) --dashQueued;
    input.hurt |= hurtQueued;
    hurtQueued = false;
    const int landings=m.landings;
    const bool planted[2]={m.feet[0].planted,m.feet[1].planted};
    m.step(input, lab);
    if (!m.stun && m.grounded && m.landings!=landings) {
        if (action.kind==Cut::Down && action.aerial && !action.rebound && groundEcho!=swingSerial &&
            action.tick>=action.timing().first && action.tick<=action.timing().last+5)
            groundAccent({m.x,m.y});
        else if (groundEcho!=swingSerial || action.kind!=Cut::Down)
            feedback.push({Cue::land_confirmed,{m.x,m.y},0,limit(.53f+.78f*m.force,0,1),m.face});
    } else if (m.grounded && !m.stun && !m.burst && !evading() && fabsf(m.vx)>55)
        for (int i=0;i<2;++i)
            if (m.feet[i].planted && !planted[i])
                feedback.push({Cue::footstep_marker,{m.feet[i].plantedX,m.y},0,
                               limit(fabsf(m.vx)/610,.40f,1),m.face});
    if (m.grounded) airCombo = 0;
    else groundCombo = comboTime = 0;
    if (m.struck) {
        receive(m);
        if (!life.alive())
            return;
    }
    if (m.started) {
        action = {};
        trail.clear();
        clearIntents();
        sounds |= 16;
        feedback.push({Cue::dash_start,{m.x-34*m.dashFace,m.y-105},0,1,m.dashFace});

    }
    if (m.kicked)
        sounds |= 64;
    if (queue) {
        const bool canChain = action.kind == Cut::None || action.tick >= action.timing().chain;
        const bool counter = riposte && pending == Cut::Across && !pendingCharge && m.grounded;
        const bool fromDodge = !evading() || (counter && dodgeAge >= Attacks::evadeLast + 1);
        const bool airLimit = !m.grounded && pending == Cut::Across &&
                              airCombo >= (advancedStep ? 2 : 1);
        if (canChain && fromDodge && !airLimit && !m.stun && !m.burst) {
            foe.tagged = nacar.tagged = boss.tagged = false;
            action = {pending, pendingFace, 1, !m.grounded};
            action.sanctumCadence = m.sanctum;
            if (counter) {
                action.variant = Attacks::Counter;
                riposte = dodgeAge = groundCombo = comboTime = 0;
                charging = false;
                chargeTicks = 0;
            } else if (pending == Cut::Across && !m.grounded) {
                if (airCombo) action.variant = Attacks::AirReturn;
                ++airCombo;
            } else if (pendingCharge && m.grounded && advancedBlade) {
                action.variant = Attacks::Charged;
                groundCombo = comboTime = 0;
            } else if (pending == Cut::Across) {
                if (groundCombo == 1 && advancedBlade) action.variant = Attacks::Return;
                else if (groundCombo == 2 && advancedBlade) action.variant = Attacks::Finish;
                else if (fabsf(m.vx) >= Attacks::movingSpeed || fabsf(input.axis) >= Attacks::movingIntent)
                    action.variant = Attacks::Moving;
                groundCombo = action.variant == Attacks::Finish ? 0 : groundCombo + 1;
                if (!advancedBlade) groundCombo = 0;
                comboTime = action.duration() + Attacks::comboGrace;
            } else {
                groundCombo = comboTime = 0;
            }
            trail.clear();
            ++swingSerial;
            for (auto &t : targets)
                t.struck = false;
            queue = 0;
        } else {
            --queue;
        }
    }
    // Turn the plunging arc into a low finish as the feet approach a landing.
    if (action.kind == Cut::Down && action.aerial)
        action.clearance = fminf(action.clearance, m.grounded ? 0 : 1 - m.brace);
    if (action.kind != Cut::None && action.tick == action.timing().sound)
        sounds |= action.kind == Cut::Down ? 4 : action.kind == Cut::Up ? 2 : 1;
    const Blade current = action.kind == Cut::None ? Blade{} : weapon(m,action);
    if (action.active() && action.tick==action.timing().first) {
        float angle=atan2f(current.tip.y-current.grip.y,(current.tip.x-current.grip.x)*action.direction);
        const bool second=action.style()==Attacks::Return || action.style()==Attacks::AirReturn;
        feedback.push({attackCue(),current.grip,angle,1,action.direction,int(second)});
    }
    if (charging && chargeTicks>=42 && !chargeCue && action.kind==Cut::None) {
        chargeCue=true;
        feedback.push({Cue::ability_charge,{m.x,m.y-124},0,1,m.face});
    }
    if (action.kind != Cut::None && (action.active() || action.tick == action.timing().first - 1))
        trail.add(current,action.tick);
    pogoContact = false;
    if (isolated)
        isolated(context,*this,m,current);
    else if (m.sanctum)
        battle(m,current);
    else if (action.kind != Cut::None)
        collide(current);
    groundFeedback(m,current);
    if (pogoContact && action.kind == Cut::Down && action.aerial && !action.rebound &&
        !m.grounded && !m.stun && m.vy >= 0 && point.y >= m.y - Attacks::pogoContactMargin &&
        (m.site < 0 ? !m.arena : m.knows(Abilities::Pogo))) {
        m.vy = -Attacks::pogoSpeed;
        m.buffer = m.grace = 0;
        action.rebound = 1;
        airCombo = 0;
    }
    sounds |= life.heal(input, m, action.kind != Cut::None || queue || freeze || evading());
}
struct Actor {
    enum { Head, Ribbon, Arm, Rear, Mantle, Body, Leg };
    static constexpr int atlasWidth = 320;
    std::unique_ptr<unsigned, decltype(&free)> atlas{nullptr, &free};
    Piece piece[7];
    int atlasHeight = 0;
    bool load(const char *path) {
        if (atlas) return true;
        Data f(path);
        for (auto &p : piece)
            if (!p.read(f)) return false;

        int order[] = {Head, Ribbon, Arm, Rear, Mantle, Body, Leg};
        std::sort(order, order + 7, [&](int a, int b) {
            return piece[a].h == piece[b].h ? a < b : piece[a].h > piece[b].h;
        });
        int skyline[atlasWidth]{}, columns[7]{}, rows[7]{};
        for (int id : order) {
            const auto &p = piece[id];
            int row = 320 * 7, column = 0;
            for (int x = 0; x + p.w <= atlasWidth; ++x) {
                int top = *std::max_element(skyline + x, skyline + x + p.w);
                if (top < row) {
                    column = x;
                    row = top;
                }
            }
            columns[id] = column;
            rows[id] = row;
            std::fill_n(skyline + column, p.w, row + p.h);
        }
        atlasHeight = *std::max_element(skyline, skyline + atlasWidth);
        atlas.reset(static_cast<unsigned *>(malloc(sizeof(unsigned) * atlasWidth * atlasHeight)));
        if (!atlas) return false;
        for (int i = 0; i < 7; ++i) {
            auto &p = piece[i];
            auto tile = atlas.get() + rows[i] * atlasWidth + columns[i];
            for (int y = 0; y < p.h; ++y)
                std::copy_n(p.pixels + y * p.w, p.w, tile + y * atlasWidth);
            free(p.pixels);
            p.pixels = tile;
            p.pitch = atlasWidth;
            p.ownsPixels = false;
        }
        return true;
    }
    void draw(unsigned *fb, const Motion &m, const Action &cut = {}, float zoom = 1, float scale = 1,
              unsigned ambient = 0xffffff, const HeroAnimation::Player *animation = nullptr,
              int motionFace = 0) {
        using Authored = HeroAnimation::Pose;
        const auto gesture = cut.gesture();
        const bool usePose = animation && cut.kind == Cut::None && animation->state != HeroAnimation::Attack;
        Authored authored = usePose ? animation->pose : Authored{};
        if(animation && !usePose)
            for(auto channel:{Authored::Mantle,Authored::Hem,Authored::Ribbon,Authored::Head})
                authored[channel]=animation->pose[channel];
        for (auto &part : piece) {
            part.ambient=ambient;
            part.zoom = zoom * scale;
            part.cool = scale < 1;
            part.light = m.immunity > 0 && !m.collapse
                             ? int(155 * Motion::ease((m.immunity - 71) / 11.f) +
                                   32 * (1 + cosf(.30f * m.immunity)) * Motion::ease(m.immunity / 20.f))
                             : 0;
        }
        // Scale around the ground contact, independent of camera projection.
        float x = (m.x - floorf(m.cam + .5f)) * m.face / scale, y = (m.y - floorf(m.camY + .5f)) / scale;
        float a = Motion::ease(m.air), run = m.sprint, step = m.stride * (1 - a);
        float wave = 2 * pi * m.phase;
        auto pose = stance(m, cut, x, y);
        float tilt = pose.tilt + authored[Authored::Spine], hip = pose.hip + authored[Authored::HipY];
        const bool fallen=usePose && animation->state==HeroAnimation::Death && m.grounded;
        const int floor=fallen?int(limit(y*zoom*scale+1,0,height)):height;
        if(fallen) hip=fminf(y-17,hip);
        Joint trunk = usePose ? Joint(tilt, pose.trunk.pivot, {pose.trunk.point.x + authored[Authored::HipX], hip})
                              : pose.trunk;
        if (usePose) {
            Vec shoulder=trunk.at(pose.arm.pivot.x+authored[Authored::ShoulderX],
                                  pose.arm.pivot.y+authored[Authored::ShoulderY]);
            pose.arm = Joint(atan2f(pose.arm.s, pose.arm.c) + authored[Authored::Sword],
                             pose.arm.pivot, shoulder);
        }
        float falling = m.fall * a, rising = m.rise * a;
        for (int j = 0; j < 2; j++) {
            auto &f = m.feet[j];
            float home = j ? 16 : -17;
            const int supportFace = motionFace ? motionFace * m.face : 1;
            float foot = x + f.offset * (f.planted ? supportFace / (cut.kind == Cut::None ? 1.f : scale) : 1.f);
            float tuck = f.planted ? 0.f : cut.weight() * a * (1 - m.brace);
            const float swing = f.planted ? 0.f : m.grounded ? Motion::ease(f.lift / 9.f) : 1.f;
            const float legGesture = j ? gesture.rear : gesture.lead;
            foot += tuck * (j ? -15 : 10) + swing * legGesture * (j ? -.83f : .83f);
            float ankle = y - 6.5f - f.lift - tuck * (j ? 6 : 20) - swing * fmaxf(0,legGesture * .55f);
            float pitch = f.pitch;
            if(usePose && (!f.planted || fallen)){
                float free=fallen?Motion::ease(m.collapse):m.grounded?Motion::ease(f.lift/8.f):1.f;
                foot += free * authored[j ? Authored::RearX : Authored::FrontX];
                ankle = fminf(y - 6.5f, ankle - free * authored[j ? Authored::RearLift : Authored::FrontLift]);
                pitch += free * authored[j ? Authored::RearPitch : Authored::FrontPitch];
            }
            Vec root = {trunk.point.x + home * .36f, hip - 3};
            float vx = foot - root.x, vy = ankle - root.y;
            float len = limit(sqrtf(vx * vx + vy * vy), .1f, 200);
            float bend = sqrtf(limit(34 * 34 - .25f * len * len, 0, 1156)) *
                         limit(step + a + m.impact + cut.weight() + m.focus + m.collapse + .1f, 0, 1);
            Vec knee = {root.x + .5f * vx + bend * vy / len, root.y + .5f * vy - bend * vx / len};
            // Anchor the calf to the ankle and keep the knee inside its textured reach.
            float calf = hypotf(knee.x - foot, knee.y - ankle);
            if (calf > 35) {
                knee.x = foot + (knee.x - foot) * 35 / calf;
                knee.y = ankle + (knee.y - ankle) * 35 / calf;
            }
            float shin = atan2f(knee.x - foot, ankle - knee.y);
            float thigh = atan2f(root.x - knee.x, knee.y - root.y);
            auto &leg = piece[Leg];
            int shade = j ? 160 : 256;
            leg.paint(fb, Joint(thigh, {182, 269}, knee), m.face, 232, 272, shade,floor);
            leg.paint(fb, Joint(shin, {182, 300}, {foot, ankle}), m.face, 262, 301, shade,floor);
            leg.paint(fb, Joint(pitch, {182, 300}, {foot, ankle}), m.face, 296, 315, shade,floor);
        }
        auto layer = [&](int part, float px, float py, float offset) {
            piece[part].paint(fb, Joint(tilt + offset, {px, py}, trunk.at(px, py)),m.face,0,320,256,floor);
        };
        float flutter = .013f + .034f * fabsf(m.wind);
        float beat = m.time * 5;
        // The hem lags behind the shoulder, then settles after the blade.
        auto wavelet = [&](float delay) {
            if (cut.kind == Cut::None) return 0.f;
            float t = limit((cut.tick - delay) / (cut.duration() - delay), 0, 1);
            float force = cut.kind == Cut::Up ? -.24f : cut.kind == Cut::Down ? .30f : .23f;
            return force * sinf(pi * t) * sinf(2 * pi * t - .55f);
        };
        float gust = .13f * m.dashPose * sinf(.37f * m.burst) + .29f * m.kickPose + .39f * m.hurtPose +
                     .24f * m.wallPose + m.focus * (.29f + .065f * sinf(beat * 2)) - .21f * m.collapse;
        layer(Ribbon, 139, 130,
              gust * 1.22f + authored[Authored::Ribbon] + gesture.ribbon + wavelet(7) + .18f * m.lag + flutter * 1.45f * sinf(beat - .8f));
        layer(Rear, 146, 155,
              gust + authored[Authored::Hem] + gesture.hem + wavelet(4) + .33f * cut.weight() * (1 - cut.sweep()) + .085f * m.wind +
                  flutter * sinf(beat - .4f));
        // The other sleeve stays behind the mantle and emerges only on
        // authored reaching poses. The wrapped sword arm bends at the elbow.
        float reach=authored[Authored::Reach]+gesture.reach;
        if(reach>.025f){
            Vec shoulder=trunk.at(174+reach*9,167-reach*6);
            piece[Arm].paint(fb,Joint(tilt-.31f-1.61f*reach,{157,173},shoulder),
                             m.face,163,205,161,floor);
        }
        auto swordArm=[&](){
            float bend=authored[Authored::Elbow]+pose.elbow;
            if(fabsf(bend)<.009f){
                piece[Arm].paint(fb,pose.arm,m.face,0,320,256,floor);
                return;
            }
            Joint lower=forearm(pose.arm,bend);
            piece[Arm].paint(fb,pose.arm,m.face,0,193,256,floor);
            piece[Arm].paint(fb,lower,m.face,188,320,256,floor);
        };
        layer(Body, 164, 185,
              .45f * m.hurtPose + .21f * m.wallPose + .25f * cut.weight() * (1 - cut.sweep()));
        layer(Mantle, 166, 151,
              gust * .67f + authored[Authored::Mantle] + gesture.mantle + wavelet(1) + .29f * cut.weight() * (1 - cut.sweep()) + .060f * m.lag +
                  flutter * .5f * sinf(beat));
        if(usePose || (cut.kind!=Cut::Up && m.focus<.55f))
            swordArm();
        layer(Head, 185, 125,
              .26f * m.focus + .36f * m.collapse - .17f * m.dashPose - .12f * m.kickPose + .16f * m.wallPose -
                  .19f * m.hurtPose +
                  cut.weight() * (cut.kind == Cut::Up     ? -.13f
                                  : cut.kind == Cut::Down ? .13f
                                                          : .035f) -
                  .50f * tilt + authored[Authored::Head] + gesture.head + .052f * (falling - rising) + .009f * step * cosf(2 * wave));
        if(!usePose && (cut.kind==Cut::Up || m.focus>=.55f))
            swordArm();
    }
};
