#pragma once
#include "nacar.h"
#include "guardian.h"
#include "survival.h"
#include "attack.h"
#include "combat_fx.h"

namespace Fauna { struct Enemy; }

struct Action {
    Cut kind = Cut::None;
    int direction = 1, tick = 0;
    bool aerial = false;
    float clearance = 1;
    Attacks::Style variant = Attacks::Standing;
    int rebound = 0;
    bool sanctumCadence = false;
    Attacks::Style style() const {
        if (kind == Cut::Up) return Attacks::Rising;
        if (kind == Cut::Down) return aerial ? Attacks::Plunge : Attacks::Low;
        return aerial && variant != Attacks::AirReturn ? Attacks::Aerial : variant;
    }
    const Attacks::Timing &timing() const { return Attacks::timing[style()]; }
    int duration() const { return sanctumCadence && timing().length < Attacks::duelRecovery ? Attacks::duelRecovery : timing().length; }
    bool active() const { return kind != Cut::None && rebound <= 1 && tick >= timing().first && tick <= timing().last; }
    bool canCancel() const { return kind == Cut::None || tick >= timing().cancel; }
    float sweep() const { return Motion::ease((tick - timing().first + 1.f) / (timing().last - timing().first + 2)); }
    Attacks::Pose gesture() const {
        if (kind == Cut::None) return {};
        float phase = tick / float(duration());
        auto pose = Attacks::sample(style(),phase);
        if (rebound > 1) {
            float lift = Motion::ease(rebound / float(Attacks::reboundLift)) *
                (1 - Motion::ease((rebound - Attacks::reboundLift) / float(Attacks::reboundSettle)));
            pose.hipX -= 9 * lift;
            pose.hipY -= 9 * lift;
            pose.spine -= .19f * lift;
            pose.head += .09f * lift;
            pose.sword -= .24f * lift;
            pose.lead += 13 * lift;
            pose.rear += 20 * lift;
            pose.hem += .16f * lift;
            pose.ribbon += .24f * lift;
        }
        return pose;
    }
    float weight() const {
        if (kind == Cut::None)
            return 0;
        return Motion::ease(tick / float(timing().first)) *
               (1 - Motion::ease((tick - timing().last - 2.f) / (duration() - timing().last - 2.f)));
    }
    float lean() const {
        if (kind == Cut::Down)
            return weight() * mix(-.17f, .30f, sweep());
        if (kind == Cut::Up)
            return weight() * mix(.22f, -.155f, sweep());
        return weight() * mix(-.16f, .31f, sweep());
    }
    float dip() const {
        if (kind == Cut::Down)
            return weight() * mix(-4, aerial ? 3 : 19, sweep());
        if (kind == Cut::Up)
            return weight() * mix(23, -4, sweep());
        return weight() * mix(17, 8, sweep());
    }
    float angle() const {
        if (kind == Cut::Down)
            return mix(-1.36f, aerial ? mix(-.25f, .86f, clearance) : -.15f, sweep());
        if (kind == Cut::Up)
            return mix(-.31f, -2.39f, sweep());
        switch (style()) {
        case Attacks::Return:    return mix(-.31f, -1.77f, sweep());
        case Attacks::Finish:    return mix(-2.03f, -.53f, sweep());
        case Attacks::AirReturn: return mix(-1.98f, -.29f, sweep());
        case Attacks::Charged:   return mix(-1.85f, -.65f, sweep());
        case Attacks::Counter:   return mix(-.38f, -1.72f, sweep());
        default:                 return mix(-1.72f, -.61f, sweep());
        }
    }

};
struct Target {
    float x, y;
    int hits = 0, flash = 0;
    bool struck = false;
};
struct Shard {
    float x, y, vx, vy;
    int age = 0;
};
struct Settings : Tuning {
    static constexpr int rows = 13;
    int capacity = Vitality::initial, energyDelta = 0, foeHud = 0;
    int stop = 5, shake = 5, edge = 12, volume = 75;
    bool boxes = false, open = false, allAbilities = false;
    int cursor = 0;
    void change(int dir) {
        if (cursor == 9) {
            capacity = int(limit(capacity + dir, 1, Vitality::slots));
            return;
        }
        if (cursor == 10) {
            energyDelta += dir;
            return;
        }
        if (cursor == 11) {
            foeHud = dir > 0;
            return;
        }
        if (cursor == 12) {
            allAbilities = dir > 0;
            return;
        }
        int *items[] = {&stop, &shake, &edge, &volume, &rush, &flight, &slide, &kick, &recoil};
        const int bounds[] = {12, 12, 25, 100, 2400, 2400, 400, 1250, 950};
        const int minimum[] = {0, 0, 0, 0, 950, 950, 60, 800, 250};
        const int steps[] = {1, 1, 1, 5, 50, 50, 25, 30, 50};
        *items[cursor] = int(limit(*items[cursor] + dir * steps[cursor], minimum[cursor], bounds[cursor]));
    }
};
struct Combat {
    Settings lab;
    Vespera foe;
    Nacar nacar;
    Guardian boss;
    bool pair = false;
    int respite = 0;
    bool cleared() const { return foe.phase == Vespera::Gone && (!pair || nacar.phase == Nacar::Gone); }
    void switchRoom(Motion &m) {
        if (!m.arena)
            startBoss(m);
        else
            restart(m,false);
    }
    void startBoss(Motion &m) {
        restart(m, true);
        m.sanctum = true;
        m.x = 726;
        m.cam = m.followX = -60;
    }
    void resetRoom(Motion &m) {
        if (m.sanctum)
            startBoss(m);
        else
            restart(m, m.arena, pair);
    }
    Vitality life;
    void receive(const Motion &m) {
        feedback.push({CombatFeedback::Cue::player_hit_confirmed,{m.x,m.y-145},0,1,m.face});
        sounds |= life.hit();
        action = {};
        trail.clear();
        clearIntents();
        dodgeAge = 0;
        shakeLife = Attacks::shakeTicks;
        shakeWeight = .88f;
    }
    void restart(Motion &m, bool arena, bool both = false) {
        Settings saved = lab;
        *this = Combat{};
        lab = saved;
        lab.energyDelta = 0;
        life.reset(lab.capacity);
        m = Motion{};
        if (arena) {
            m.arena = true;
            pair = both;
            m.x = 1480;
            m.cam = m.followX = m.x - width * .5f;
        }
    }
    Action action;
    Attacks::Trail trail;
    CombatFeedback::Feed feedback;
    unsigned groundEcho=0;
    CombatFeedback::Cue attackCue() const {
        using CombatFeedback::Cue;
        if (action.kind==Cut::Up) return Cue::attack_active_up;
        if (action.kind==Cut::Down) return Cue::attack_active_down;
        if (action.style()==Attacks::Charged) return Cue::attack_charged_release;
        return action.style()==Attacks::Finish || action.style()==Attacks::Counter ?
               Cue::attack_active_heavy : Cue::attack_active_light;
    }
    void shakeCamera(Motion &m,float zoom,bool reduced=false) const {
        float t=shakeLife;
        float strength=(reduced?.35f:1.f)*lab.shake*shakeWeight;
        float amount=strength*t*t/(Attacks::shakeTicks*Attacks::shakeTicks*zoom);
        m.cam+=amount*sinf(1.67f*t);
        m.camY+=amount*.63f*cosf(1.2f*t);
    }
    void groundAccent(Point2 position) {
        groundEcho=swingSerial;
        feedback.push({CombatFeedback::Cue::confirmed_ground_hit,position,
                       0,action.aerial?.9f:.49f,action.direction,0,CombatFeedback::Material::stone});
    }
    void groundFeedback(const Motion &m, Blade current) {
        if (action.kind!=Cut::Down || !action.active() || groundEcho==swingSerial ||
            current.tip.y<=current.grip.y) return;
        float depth=1.01f;
        for (auto b:m.layout()) {
            if (b.y<current.grip.y || b.y>current.tip.y) continue;
            const float u=(b.y-current.grip.y)/(current.tip.y-current.grip.y);
            const float x=mix(current.grip.x,current.tip.x,u);
            if (x>=b.x && x<=b.x+b.w) depth=fminf(depth,u);
        }
        if (depth>1) return;
        groundAccent({mix(current.grip.x,current.tip.x,depth),mix(current.grip.y,current.tip.y,depth)});
    }
    bool pogoContact = false;
    float shakeWeight = 1;
    unsigned swingSerial=0;
    Target targets[4] = {{620, 773}, {925, 575}, {1525, 603}, {1940, 380}};
    Shard sparks[64]{};
    unsigned nextSpark = 0;
    int freeze = 0, shakeLife = 0, queue = 0;
    int pendingFace = 1;
    Cut pending = Cut::None;
    bool fineEdge=false,seedRelic=false;
    int edgeCarry=0,lumeCarry=0;
    bool jumpQueued = false, hurtQueued = false;
    int dashQueued = 0, dodgeQueued = 0, dodgeAge = 0, dodgeCooldown = 0, dodgeFace = 1, riposte = 0;
    int groundCombo = 0, comboTime = 0, airCombo = 0, chargeTicks = 0;
    bool charging = false, pendingCharge = false, perfect = false, chargeCue = false;
    bool evading() const { return dodgeAge > 0; }
    void clearIntents() {
        queue = jumpQueued = hurtQueued = dashQueued = dodgeQueued = riposte = 0;
        comboTime = groundCombo = chargeTicks = 0;
        charging = pendingCharge = chargeCue = false;
    }
    void defend(Motion &m, int direction) {
        if (!life.alive() || m.immunity) return;
        if (dodgeAge >= Attacks::evadeFirst && dodgeAge <= Attacks::evadeLast) {
            if (!perfect && dodgeAge <= Attacks::perfectLast) {
                perfect = true;
                riposte = Attacks::riposteWindow;
                evadeFlash = 16;
                if (freeze < lab.stop) freeze=lab.stop;
                feedback.push({CombatFeedback::Cue::dodge_perfect_confirmed,{m.x,m.y-108},0,1,dodgeFace});
                sounds |= PerfectCue;
            }
            return;
        }
        m.recoil(direction,lab);
        receive(m);
        if (freeze < lab.stop) freeze=lab.stop;
    }
    unsigned seed = 41;
    static constexpr unsigned PerfectCue = 1u << 31;
    unsigned sounds = 0;
    int evadeFlash = 0;
    Blade blade{};
    enum Material {Practice, Shell, Pearl, Armour};
    Material material=Practice;
    static Material surface(const Vespera&){return Shell;}
    static Material surface(const Nacar&){return Pearl;}
    static Material surface(const Guardian&){return Armour;}
    static Material surface(const Fauna::Enemy &enemy);
    int flash = 0;
    Point2 point{};
    float noise() {
        seed = seed * 1664525u + 1013904223u;
        return float(seed >> 16) / 65536;
    }
    void impact(Target &target, Point2 pos) {

        target.struck = true;
        target.hits++;
        life.add(1);
        target.flash = 24;
        burstAt(pos,Practice,action.kind,action.direction);
        pogoContact = true;
    }
    void burstAt(Point2 pos, Material type = Practice, Cut cut = Cut::None, int direction = 1) {
        material = type;
        impactCut = cut;
        impactDirection = direction;
        lethal = false;
        point = pos;
        int pause=lab.stop;
        if (action.kind!=Cut::None && action.active())
            pause=(pause*action.timing().stopPercent+50)/100;
        if (freeze<pause) freeze=pause;
        shakeLife=Attacks::shakeTicks;
        const bool heavy=action.kind!=Cut::None && action.timing().stopPercent>=140;
        shakeWeight=(heavy?.72f:.37f)*(type==Pearl?.75f:1.f);
        if (cut!=Cut::None) {
            auto medium=type==Armour || type==Practice ? CombatFeedback::Material::armor : CombatFeedback::Material::Default;
            float angle=cut==Cut::Up ? -pi/2 : cut==Cut::Down ? pi/2 : (direction>0?-.25f:pi+.25f);
            feedback.push({CombatFeedback::Cue::confirmed_hit,pos,angle,heavy?1.f:.68f,direction,int(type),medium});
        }
        flash = 12;
        sounds |= 8;
        for (int i = 0; i < 23; ++i) {
            auto &s = sparks[nextSpark++ % 64];
            float a = noise() * 2 * pi;
            float speed = 145 + noise() * 470;
            s = {pos.x, pos.y, cosf(a) * speed, sinf(a) * speed - 80, 18 + int(21 * noise())};
        }
    }
    static Point2 nearest(Blade b, float x, float y) {
        float dx = b.tip.x - b.grip.x, dy = b.tip.y - b.grip.y;
        float t = limit(((x - b.grip.x) * dx + (y - b.grip.y) * dy) / (dx * dx + dy * dy + .0001f), 0, 1);
        return {b.grip.x + dx * t, b.grip.y + dy * t};
    }
    void collide(Blade current) {
        if (action.active()) {
            for (auto &t : targets)
                if (!t.struck) {
                    for (int k = 1; k <= 4; ++k) {
                        float u = action.tick == action.timing().first ? 1 : k * .25f;
                        Blade b{{mix(blade.grip.x, current.grip.x, u), mix(blade.grip.y, current.grip.y, u)},
                                {mix(blade.tip.x, current.tip.x, u), mix(blade.tip.y, current.tip.y, u)}};
                        auto p = nearest(b, t.x, t.y);
                        float dist = hypotf(p.x - t.x, p.y - t.y);
                        if (dist <= 46 + lab.edge) {
                            impact(t, p);
                            break;
                        }
                    }
                }
        }
        blade = current;
    }
    Cut impactCut = Cut::None;
    int impactDirection = 1;
    bool lethal = false;
    template <class Enemy> void strike(Enemy &target, const Enemy &old, Blade next);
    template <class Enemy> void incoming(Enemy &target, Motion &m, float radius);
    void battle(Motion &m, Blade next);
    void duel(Motion &m, Blade next);
    using EncounterHook = void (*)(void *,Combat &,Motion &,Blade);
    void step(Motion &m, Input input, Cut request, EncounterHook isolated=nullptr, void *context=nullptr);
};

// Distance from the hook's two curved sections to the player's solid rectangle.
// Axis expansion covers the straight edges. Four round caps cover the corners.
inline bool touches(Blade b, const Motion &m, float radius) {
    float l = m.x - Motion::half, r = m.x + Motion::half, t = m.y - Motion::tall, d = m.y;
    auto crosses = [&](float x0, float x1, float y0, float y1) {
        float lo = 0, hi = 1;
        auto clip = [&](float start, float delta, float low, float high) {
            if (fabsf(delta) < .0001f)
                return start >= low && start <= high;
            float a = (low - start) / delta, z = (high - start) / delta;
            lo = fmaxf(lo, fminf(a, z));
            hi = fminf(hi, fmaxf(a, z));
            return lo <= hi;
        };
        return clip(b.grip.x, b.tip.x - b.grip.x, x0, x1) && clip(b.grip.y, b.tip.y - b.grip.y, y0, y1);
    };
    if (crosses(l - radius, r + radius, t, d) || crosses(l, r, t - radius, d + radius))
        return true;
    for (int j = 0; j < 4; j++) {
        float x = j & 1 ? l : r, y = j & 2 ? t : d;
        auto p = Combat::nearest(b, x, y);
        if (hypotf(p.x - x, p.y - y) <= radius)
            return true;
    }
    return false;
}
template <class Enemy> inline void Combat::strike(Enemy &target, const Enemy &old, Blade next) {
    if (target.alive() && action.active() && !target.tagged) {
        float lo = fminf(fminf(blade.grip.x, blade.tip.x), fminf(next.grip.x, next.tip.x));
        float hi = fmaxf(fmaxf(blade.grip.x, blade.tip.x), fmaxf(next.grip.x, next.tip.x));
        // Largest horizontal offset of any hurt region, including the Guardian.
        const float padding = 365 + lab.edge;
        if (fminf(old.x, target.x) > hi + padding || fmaxf(old.x, target.x) < lo - padding)
            return;
        Disc current[3], prior[3];
        for (int j = 0; j < 3; ++j) {
            current[j] = target.body(j);
            prior[j] = old.face == target.face ? old.body(j) : current[j];
        }
        for (int i = 1; i <= 5 && !target.tagged; i++) {
            float u = action.tick == action.timing().first ? 1 : i * .2f;
            auto lerp = [&](Point2 a, Point2 b) { return Point2{mix(a.x, b.x, u), mix(a.y, b.y, u)}; };
            Blade sample{lerp(blade.grip, next.grip), lerp(blade.tip, next.tip)};
            for (int j = 0; j < 3; j++) {
                const auto &part = current[j];
                auto center = lerp(prior[j].center, part.center);
                auto p = nearest(sample, center.x, center.y);
                if (hypotf(p.x - center.x, p.y - center.y) <= part.radius + lab.edge) {
                    int previous = freeze;
                    burstAt(p,surface(target),action.kind,action.direction);
                    int damage=1,gain=1;
                    if(fineEdge && (edgeCarry+=12)>=100){edgeCarry-=100;++damage;}
                    if(seedRelic && (lumeCarry+=8)>=100){lumeCarry-=100;++gain;}
                    sounds |= target.hurt(action.direction, action.kind, action.aerial,damage);
                    if(target.tagged)life.add(gain);
                    lethal = !target.alive();
                    pogoContact = true;
                    int weight = lethal ? Attacks::lethalStopPercent : action.timing().stopPercent;
                    freeze = (lab.stop * weight + 50) / 100;
                    if (previous > freeze) freeze = previous;
                    for (int n = 0; n < 23; n++) {
                        auto &p = sparks[(nextSpark - 1 - n) % 64];
                        float impulse = 175.f + noise() * 290;
                        if (action.kind == Cut::Across)
                            p.vx += action.direction * impulse;
                        else
                            p.vy += (action.kind == Cut::Up ? -1 : 1) * impulse;
                    }
                    break;
                }
            }
        }
    }
}
template <class Enemy> inline void Combat::incoming(Enemy &target, Motion &m, float radius) {
    if (target.dangerous() && !target.spent && !m.immunity) {
        for (int i = 0; i < 2; i++) {
            Blade contact{target.edge(i), target.edge(i + 1)};
            if (!touches(contact, m, radius) ||
                !m.clearLine(target.x, target.y, m.x, m.y - 136) ||
                !m.clearLine(contact.grip.x, contact.grip.y, contact.tip.x, contact.tip.y))
                continue;
            target.spent = true;
            defend(m,target.face);
            break;
        }
    }
}

inline void Combat::battle(Motion &m, Blade next) {
    Guardian old = boss;
    int cue = boss.step(m);
    if (cue == Guardian::Impact) {
        shakeLife = Attacks::shakeTicks;
        shakeWeight = 1;
    }
    sounds |= cue;
    if (boss.vulnerable())
        strike(boss, old, next);
    blade = next;
    if (!m.immunity && !boss.spent)
        boss.hazards([&](Blade b, float r) {
            if (!boss.spent && touches(b, m, r)) {
                boss.spent = true;
                if (boss.move==Guardian::Missile) boss.shotLife=0;
                int dir = boss.move == Guardian::Rush || boss.move == Guardian::Reap || boss.move == Guardian::Missile ? boss.face
                                                                            : (m.x > boss.x ? 1 : -1);
                defend(m,dir);
            }
        });
}
inline void Combat::duel(Motion &m, Blade next) {
    Vespera old = foe;
    if (respite)
        --respite;
    sounds |= foe.step(m, !pair || (!nacar.committed() && !respite));
    if (action.active() && foe.alive() && !foe.tagged &&
        m.clearLine(m.x, m.y - 136, foe.x, foe.y))
        strike(foe, old, next);
    if (pair) {
        if (old.committed() && !foe.committed())
            respite = 30;
        Nacar prior = nacar;
        sounds |= nacar.step(m, foe, !foe.committed() && !respite);
        if (action.active() && nacar.alive() && !nacar.tagged &&
            m.clearLine(m.x, m.y - 136, nacar.x, nacar.y))
            strike(nacar, prior, next);
        if (prior.committed() && !nacar.committed())
            respite = 30;
    }
    blade = next;
    incoming(foe, m, 13);
    if (pair)
        incoming(nacar, m, 9);
}
