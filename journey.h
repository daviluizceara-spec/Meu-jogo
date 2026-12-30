#pragma once
#include "actor.h"
#include "journal.h"
#include "passage.h"
#include "story.h"
#include "interativos.h"
#include <initializer_list>

struct Journey {
    Journal journal;
    Tale::Book book;
    HeroAnimation::Player heroAnimation;
    Interactive::State interactives;
    int checkpoint = Ruins::Spring, flags = 0;
    std::set<int> visits;
    std::vector<unsigned char> defeated;
    bool visited(int id) const { return visits.count(id) != 0; }
    int banner=0, bellKick=0, bellCooldown=0;
    int timer = 0, note = 0, toast = 0, toastSpan=300;
    bool airborne = false, dashed = false;
    const char *message = nullptr;
    static constexpr int bellTime = 120 * 16, flightTime = 120 * 4;
    void announce(const char *text) {
        message = text;
        toast = toastSpan = 300;
    }
    Abilities::Mask learned = 0, revealed = 0;
    int discovery = 0;
    unsigned discoverySerial = 0;
    Abilities::Mask known() const {return Progression::earned(flags,learned);}
    void abilities(Combat &c, Motion &m) {
        const auto found = known();
        m.flags = flags;
        m.powers = Abilities::resolve(found,journal.current.inactive());
        if (c.lab.allAbilities) m.powers |= Abilities::moves;
        m.twinDash = m.knows(Abilities::DoubleDash);
        m.swift = m.knows(Abilities::Wind);
        c.life.quick = m.knows(Abilities::Glass);
        c.life.reserve = Progression::maxLume(found);
        c.life.add(0);
    }
    const Progression::Discovery *nearAbility(const Motion &m) const {
        if (m.site < 0 || m.sanctum || !m.grounded || m.stun || m.burst) return nullptr;
        for (auto &d : Progression::discoveries) {
            if (d.site != m.site || (known() & d.power)) continue;
            const auto *p = d.anchor();
            if (p && fabsf(m.x-p->x) <= 122 && fabsf(m.y-p->y) < 4) return &d;
        }
        return nullptr;
    }
    void reveal(Combat &c, Abilities::Mask powers) {
        for (auto &item : Abilities::catalog)
            if (powers & item.power) {
                revealed = item.power;
                discovery = 388;
                ++discoverySerial;
            }
        if (powers) c.sounds |= Vitality::Mend;
    }
    void learn(Combat &c, Motion &m, Abilities::Power power) {
        const auto found = known();
        auto definition = Abilities::definition(power);
        if (!definition || (found & power) || (found & definition->needs) != definition->needs ||
            !(power & Abilities::saved)) return;
        learned |= power;
        abilities(c,m);
        reveal(c,power);
        store(m);
    }
    void reward(Combat &c, Motion &m, int bit, const char *text) {
        if (flags & bit) return;
        const auto prior = known();
        flags |= bit;
        abilities(c, m);
        announce(text);
        const auto unlocked = Abilities::resolve(known()) & ~Abilities::resolve(prior);
        // A single discovery card is shown. Its title names the enabling technique
        // whenever one event also awards an upgrade or a charm.
        constexpr Abilities::Mask techniques = Abilities::moves;
        reveal(c,unlocked & techniques ? unlocked & techniques : unlocked);
        c.sounds |= Vitality::Mend;
        store(m);
    }
    void challenges(Combat &c, Motion &m) {
        using namespace Ruins;
        auto &l = level(m.site);
        if (timer) {
            if (!--timer) {
                announce("TENTE DE NOVO");
                return;
            }
            if (auto s = l.find(BellStep, note + 1)) {
                if (m.grounded && m.y == s->y && fabsf(m.x - s->x) < 150) {
                    ++note;
                    bellKick=108;
                    if(!bellCooldown){
                        c.sounds |= Guardian::Toll;
                        bellCooldown=60;
                    }
                    if (note == 3) {
                        timer = 0;
                        reward(c, m, Chime, "CARRILHÃO   MAIS LUME AO DESCANSAR");
                        c.life.add(c.life.reserve);
                    }
                }
            } else if (auto p = l.find(Landing)) {
                airborne |= !m.grounded;
                dashed |= m.started && m.airDash;
                if (airborne && m.grounded) {
                    timer = 0;
                    if (dashed && m.y == p->y && fabsf(m.x - p->x) < 210)
                        reward(c, m, Wind, "VENTO   DASH RECARREGA MAIS RAPIDO");
                    else
                        announce("TENTE DE NOVO");
                }
            }
        }
        if (!c.action.active() || c.freeze)
            return;
        // Use the current blade segment, not the distance from the hero.
        for (auto kind : {Crystal, Resonator}) {
            auto p = l.find(kind);
            bool high = kind == Resonator;
            int bit = high ? Echo : Glass;
            if (!p || (flags & bit) || (high && c.action.kind != Cut::Up))
                continue;
            float y = p->y - (high ? 325 : 134);
            auto hit = Combat::nearest(weapon(m, c.action), p->x, y);
            if (hypotf(hit.x - p->x, hit.y - y) <= (high ? 100.f : 69.f) && m.clearLine(m.x, m.y - 125, hit.x, hit.y)) {
                c.burstAt(hit);
                reward(c, m, bit, high ? "ECO   LUME EXTRA AO VENCER INIMIGOS" : "VIDRO   CURA MAIS RAPIDA");
            }
        }
    }
    int fade = 0, destination = -1, entrance = 0, elevation = 0, wait = 0, notice = 0;
    bool failed = false, restoring = false, leaving = false, duel = false;
    static constexpr int span = 30;
    float exitHeight=0;
    int crossing=0, link=-1, departure=-1;
    Ruins::Side direction=Ruins::Inside;
    int blendTime()const {return crossing?0:fade;}
    Block arena[Ruins::Level::maxBlocks + 1];
    void begin(Combat &c, Motion &m, const char *folder) {
        journal.open(folder);
        enterSaved(c,m);
    }
    void enterSaved(Combat &c, Motion &m) {
        using namespace Ruins;
        visits=journal.current.visited;
        journal.events=journal.current.events;
        defeated.clear();
        flags = journal.current.region();
        learned = journal.current.powers();
        checkpoint = journal.current.rest;
        auto p = level(checkpoint).find(journal.current.revision ? Seat : Start);
        enter(c, m, checkpoint, p->x, p->y, true);
        fade = span;
    }
    // Keep the existing boss attack coordinates. Transform the authored collision and
    // positions into that frame and close only the marked opening for this fight.
    void fight(Combat &c, Motion &m, const Ruins::Level &l) {
        using namespace Ruins;
        auto a = l.find(Throne), b = l.find(Boss), p = l.find(Floor);
        int dx = (l.w - 2760) / 2, dy = p->y - 900;
        c.startBoss(m);
        m.x = a->x - dx;
        m.y = a->y - dy;
        c.boss.x = b->x - dx;
        c.boss.y = b->y - dy;
        for (int i = 0; i < l.count; i++) {
            arena[i] = l.blocks[i];
            arena[i].x -= dx;
            arena[i].y -= dy;
        }
        arena[l.count] = {p->x - dx, p->y - dy, p->w, p->h, false};
        m.terrain = {l.count + 1, arena};
    }
    void enter(Combat &c, Motion &m, int id, int x, int y, bool refill, bool battle = false) {
        using namespace Ruins;
        banner=216;
        bellKick=bellCooldown=0;
        book.resetRoom();
        auto life = c.life;
        auto &l = level(id);
        if (defeated.size() != world().levels.size()) defeated.resize(world().levels.size(), 0);
        auto v = l.find(Moth), n = l.find(Jelly);
        if (battle)
            fight(c, m, l);
        else {
            c.restart(m, true, n != nullptr);
            m.terrain = {l.count, l.blocks};
            m.mapW = l.w;
            m.mapH = l.h;
            m.x = x;
            m.y = y;
            m.face = x > l.w - 500 ? -1 : 1;
            m.followMap(true);
            unsigned dead = defeated[id];
            if (id == Choir && (flags & Chorus))
                dead = 3;
            if (v && !(dead & 1)) {
                auto &f = c.foe;
                f.origin = f.x = v->x;
                f.y = v->y - 290;
                f.base = v->y - 900;
                f.left = 180;
                f.right = l.w - 180;
                for (auto b : m.layout()) {
                    if (b.ledge || b.y >= v->y - 95 || b.y + b.h <= v->y - 480)
                        continue;
                    if (b.x + b.w <= v->x)
                        f.left = fmaxf(f.left, b.x + b.w + 165);
                    if (b.x >= v->x)
                        f.right = fminf(f.right, b.x - 165);
                }
            } else {
                c.foe.hp = 0;
                c.foe.phase = Vespera::Gone;
            }
            if (n && !(dead & 2)) {
                auto &a = c.nacar;
                a.x = a.origin = n->x;
                a.y = n->y;
                a.right = l.w;
                int ground = l.h;
                for (auto b : m.layout())
                    if (!b.ledge && b.x <= n->x && b.x + b.w > n->x && b.y >= n->y && b.y < ground)
                        ground = b.y;
                a.base = ground - 900;
                a.patrol = x < n->x ? -1 : 1;
            } else {
                c.nacar.hp = 0;
                c.nacar.phase = Nacar::Gone;
            }
        }
        if (!refill) {
            life.channel = life.bloom = life.wound = 0;
            life.released = false;
            c.life = life;
        } else {
            int hearts = Progression::maxHealth(known());
            if (c.lab.capacity < hearts)
                c.lab.capacity = hearts;
            c.life.reset(c.lab.capacity);
        }
        m.site = id;
        heroAnimation = {};
        m.flags = flags;
        interactives.enter(m,flags);
        if(interactives.closed()){
            std::copy_n(l.blocks,l.count,arena);
            arena[l.count]=interactives.barrier();
            m.terrain={l.count+1,arena};
        }
        abilities(c, m);
        timer = note = wait = 0;
        visits.insert(id);
        journal.visited=visits;
    }
    void store(Motion &m) {
        m.flags = flags;
        failed = !journal.commit(checkpoint,flags,journal.current.story(),learned,journal.current.inactive());
        notice = failed ? 360 : 124;
    }
    void travel(int id, int x, int y, bool refill = false, bool battle = false) {
        crossing=0; link=departure=-1;
        destination = id;
        entrance = x;
        elevation = y;
        restoring = refill;
        leaving = true;
        duel = battle;
        fade = 1;
    }
    bool arrivalDue() const {
        return leaving && fade >= (crossing ? Crossing::fadeOut : span-1);
    }
    void cancelTravel() {
        destination=-1;
        leaving=false;
        link=departure;
        departure=-1;
        if(crossing) {fade=0;crossing=Crossing::fadeIn;}
        else fade=span;
        announce("NÃO FOI POSSÍVEL ABRIR A PASSAGEM");
    }
    void retry(Combat &c, Motion &m) {
        using namespace Ruins;
        if (m.site < 0) {
            c.resetRoom(m);
            return;
        }
        std::fill(defeated.begin(), defeated.end(), 0);
        notice = 0;
        wait = 0;
        int site = m.sanctum ? Shrine : checkpoint;
        auto p = level(site).find(m.sanctum ? Throne : Seat);
        travel(site, p->x, p->y, true);
    }
    void training(Combat &c, Motion &m) {
        using namespace Ruins;
        crossing=0; link=departure=-1;
        fade = notice = wait = 0;
        leaving = false;
        if (m.site >= 0)
            c.startBoss(m);
        else if (!m.arena) {
            auto p = level(checkpoint).find(Seat);
            enter(c, m, checkpoint, p->x, p->y, true);
        } else
            c.switchRoom(m);
    }
    const Ruins::Point *near(const Motion &m) const {
        using namespace Ruins;
        if (m.site < 0 || m.sanctum || !m.grounded || m.stun || m.burst)
            return nullptr;
        auto &l = level(m.site);
        const Point *best = nullptr;
        float dist = 10000;
        for (int i = 0; i < l.n; i++) {
            auto &p = l.points[i];
            if (p.kind == Exit || (!p.state.empty() && journal.events.count(p.state)))
                continue;
            if (p.kind == Objective && (p.lock == Chorus || (flags & p.lock)))
                continue;
            if (p.kind == Lever && (flags & p.lock))
                continue;
            if (p.kind == Relic && (flags & Feather))
                continue;
            if (p.kind == Throne && (flags & Victory))
                continue;
            if ((p.kind == Chimes && (flags & Chime)) || (p.kind == Launch && (flags & Wind)) ||
                (p.kind == Crest && (flags & Plume)))
                continue;
            if (p.kind != Chimes && p.kind != Launch && p.kind != Crest && p.kind != Dock && p.kind != Lift &&
                p.kind != Balcony && p.kind != Lever && p.kind != Seat && p.kind != Font &&
                p.kind != Relic && p.kind != Objective && p.kind != Throne)
                continue;
            float dx = fabsf(m.x - p.x);
            if (dx < dist && dx <= 142 && fabsf(m.y - p.y) < 4) {
                best = &p;
                dist = dx;
            }
        }
        return best;
    }
    int encounter(const Combat &c, const Motion &m) const {
        if (fade || wait || timer || m.site<0 || m.sanctum || !m.grounded || m.stun || m.burst ||
            c.lab.open || c.freeze || !c.life.alive() || c.life.channel || c.action.kind!=Cut::None || near(m))
            return -1;
        if ((c.foe.phase!=Vespera::Gone && hypotf(c.foe.x-m.x,c.foe.y-m.y+132)<750) ||
            (c.pair && c.nacar.phase!=Nacar::Gone && hypotf(c.nacar.x-m.x,c.nacar.y-m.y+132)<750))
            return -1;
        return book.closest(m,journal.current.story());
    }
    // Called once per input poll, not once per physics substep.
    bool interact(const Combat &c,const Motion &m,Tale::Command cmd,bool use,int steps) {
        book.tick(steps);
        if (book.open()) {
            if(m.site<0 || fade || (book.npc>=0 && Tale::people[book.npc].site!=m.site))
                cmd.cancel=true;
            book.input(cmd,journal,checkpoint,flags);
            return true;
        }
        if(cmd.cancel) return false;
        if(cmd.log && !fade && !wait && !timer && !c.lab.open && m.site>=0 && !m.sanctum && c.life.alive()) {
            book.input(cmd,journal,checkpoint,flags);
            return true;
        }
        if(!use) return false;
        int k=encounter(c,m);
        if(k<0) return false;
        book.start(k,journal,checkpoint,flags);
        return true;
    }
    void step(Combat &c, Motion &m, Input in, Cut cut, bool use) {
        const int oldWait = wait, oldFlags = flags, oldTimer = timer, oldEnergy = c.life.energy;
        const auto oldLearned = learned;
        const auto oldEvents = journal.events.size();
        const bool oldLeaving = leaving;
        stepWorld(c,m,in,cut,use);
        bool used = use && (wait > oldWait || flags != oldFlags || learned != oldLearned || journal.events.size() != oldEvents || timer > oldTimer ||
                            c.life.energy > oldEnergy || (leaving && !oldLeaving && !crossing));
        heroAnimation.advance(m,c,in,used);
    }
    void stepWorld(Combat &c, Motion &m, Input in, Cut cut, bool use) {
        using namespace Ruins;
        if (m.site < 0) {
            c.step(m, in, cut);
            return;
        }
        abilities(c,m);
        if (discovery) --discovery;
        if(crossing && leaving){
            if(++fade<=Crossing::fadeOut)return;
            float vx=m.vx,vy=m.vy,clock=m.time;
            int face=m.face,burst=m.burst,cool=m.cooldown,immune=m.immunity;
            bool air=m.airDash,held=m.held;
            const auto *gate=departure>=0 ? &level(m.site).points[departure] : nullptr;
            enter(c,m,destination,entrance,elevation,false);
            fade=0; leaving=false; departure=-1;
            if(gate && !gate->visible(flags,&journal.events)){
                if(gate->id>0) flags|=Discovered;
                else journal.events.insert("descoberta."+gate->key);
                store(m);
            }
            m.time=clock; m.face=face; m.held=held; m.immunity=immune;
            m.vx=vx; m.cooldown=cool;
            if(direction==Bottom){
                m.y-=130; m.vy=limit(vy,320,1100); m.grounded=false;
            }else if(direction==Top){
                m.vy=limit(vy,-700,-350); m.grounded=false;
            }else{
                m.burst=burst; m.dashFace=face; m.airDash=air;
                float lift=limit(exitHeight,0,160);
                // Limit lift by actual ceiling clearance at the arrival.
                for(auto b:m.layout())if(!b.ledge&&m.overlap(b)&&b.y+b.h<=m.y)
                    lift=fminf(lift,m.y-Motion::tall-b.y-b.h);
                if(lift>0){m.y-=lift;m.grounded=false;m.vy=vy;}
            }
            m.lookAhead=limit(vx*.15f,-125,125);
            m.followMap(true);
            return;
        }
        if(crossing)--crossing;
        if (fade) {
            if (leaving) {
                if (++fade >= span) {
                    enter(c, m, destination, entrance, elevation, restoring, duel);
                    leaving = false;
                }
            } else
                --fade;
            return;
        }
        if(banner>0)--banner;
        if(bellKick)--bellKick;
        if(bellCooldown)--bellCooldown;
        if (toast)
            --toast;
        if (notice)
            --notice;
        if (wait) {
            c.step(m, {}, Cut::None);
            m.focus = sinf(pi * (wait--) / 96.f);
            return;
        }
        float lastY=m.y;
        bool mothPresent = c.foe.phase != Vespera::Gone;
        bool jellyPresent = c.nacar.phase != Nacar::Gone;
        const bool frozen=c.freeze>0;
        c.step(m, in, cut);
        if(!frozen&&!book.open()&&!m.sanctum&&c.life.alive()&&interactives.step(m,c)){
            flags|=Discovered;
            const auto &l=level(m.site);
            m.terrain={l.count,l.blocks};
            store(m);
        }
        if (!c.life.alive()) {
            if (c.life.fallen >= 176)
                retry(c, m);
            return;
        }
        if (m.sanctum) {
            if (c.boss.state == Guardian::Gone) {
                reward(c, m, Victory, "DASH AEREO DUPLO   GUINCHO DA NASCENTE ATIVO");
                toast = toastSpan = 660;
                auto p = level(Shrine).find(Throne);
                travel(Shrine, p->x, p->y);
            }
            return;
        }
        challenges(c, m);
        auto &dead = defeated[m.site];
        const unsigned before = dead;
        if (c.foe.phase == Vespera::Gone) dead |= 1;
        if (c.nacar.phase == Nacar::Gone) dead |= 2;
        if (m.knows(Abilities::Echo)) {
            unsigned changed = before ^ dead;
            if ((changed & 1) && mothPresent)
                c.life.add(2);
            if ((changed & 2) && jellyPresent)
                c.life.add(2);
        }
        if (m.site == Choir && !(flags & Chorus) && c.cleared()) {
            reward(c, m, Chorus, "CORO   SANTUARIO ABERTO");
            c.sounds |= Guardian::Toll;
        }
        if(!m.stun && !c.freeze && !c.lab.open && !c.life.channel && !book.open()){
            auto &l=level(m.site);
            for(int i=0;i<l.n;i++){
                auto &d=l.points[i];
                if(d.kind!=Exit)continue;
                if(link==i){
                    if(!crossing && (fabsf(m.x-d.x)>d.w*.5f+55 || fabsf(m.y-d.y)>310 ||
                        (d.side==Top && m.grounded && !in.down && !in.jump && fabsf(in.axis)<.1f)))link=-1;
                    else continue;
                }
                if (crossing || interactives.blocks(d) || !Crossing::crosses(d,m,lastY,in)) continue;
                if (!m.knows(d.need)) {
                    // Keep the player on the ledge when the directional gate is sealed.
                    if (d.side == Left || d.side == Right) {
                        m.x = d.x + (d.side == Left ? Motion::half : -Motion::half);
                        m.vx = 0;
                    }
                    continue;
                }
                if (!Crossing::available(d,flags,m.powers,&journal.events)) continue;
                travel(d.target,d.spawn,d.elevation);
                departure=i; direction=d.side; link=d.partner; exitHeight=d.y-m.y;
                crossing=Crossing::fadeIn;
                return;
            }
        }
        if (!use || m.stun || c.freeze || c.lab.open || cut != Cut::None || c.action.kind != Cut::None ||
            c.life.channel)
            return;
        if (const auto *d = nearAbility(m)) {
            learn(c,m,d->power);
            return;
        }
        auto p = near(m);
        if (!p)
            return;
        switch (p->kind) {
        case Dock: {
            if (!(flags & Ferry)) {
                if (m.site == Vigil)
                    reward(c, m, Ferry, "BALSA   NASCENTE E VIGILIA LIGADAS");
                break;
            }
            int id = m.site == Spring ? Vigil : Spring;
            auto to = level(id).find(Dock);
            travel(id, to->x, to->y);
            break;
        }
        case Balcony:
        case Lift: {
            if (p->kind == Lift && !(flags & Victory))
                break;
            auto to = level(m.site).find(p->kind == Lift ? Balcony : Lift);
            travel(m.site, to->x, to->y);
            break;
        }
        case Launch:
        case Chimes:
            if (timer)
                break;
            timer = p->kind == Launch ? flightTime : bellTime;
            note = toast = 0;
            airborne = dashed = false;
            c.sounds |= Guardian::Toll;
            break;
        case Seat:
            wait = 96;
            m.vx = 0;
            checkpoint = m.site;
            std::fill(defeated.begin(), defeated.end(), 0);
            c.life.reset(c.lab.capacity);
            abilities(c, m);
            c.life.add(m.knows(Abilities::Well) ? c.life.reserve : 2);
            c.sounds |= Vitality::Mend;
            store(m);
            break;
        case Crest:
        case Relic:
            if (c.lab.capacity < Vitality::slots)
                ++c.lab.capacity;
            c.life.reset(c.lab.capacity);
            reward(c, m, p->kind == Crest ? Plume : Feather, "PENA   MAIS UMA VIDA");
            break;
        case Font:
            if (c.life.energy < c.life.reserve) {
                c.life.add(c.life.reserve);
                c.sounds |= Vitality::Gather;
            }
            break;
        case Lever:
        case Objective:
            if (!p->state.empty()) {
                journal.events.insert(p->state);
                c.sounds |= Vitality::Gather;
                store(m);
                break;
            }
            reward(c, m, p->lock,
                   p->lock == Clasp  ? "PRESILHA   SANTUARIO ABERTO"
                   : p->lock == Gate ? "ESCADA   ATRIO E PONTE"
                                     : "RAIZES   JARDIM E PONTE");
            c.sounds |= p->lock == Clasp ? int(Guardian::Toll) : int(Vitality::Gather);
            break;
        case Throne:
            travel(Shrine, p->x, p->y, false, true);
            break;
        default:
            break;
        }
    }
};
