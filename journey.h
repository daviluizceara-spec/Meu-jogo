#pragma once
#include "fauna.h"
#include "rope.h"
#include "actor.h"
#include "journal.h"
#include "passage.h"
#include "economy.h"
#include "interativos.h"
#include "special.h"
#include "prologue.h"
#include <initializer_list>

struct Journey {
    Journal journal;
    Tale::Book book;
    Prologue::State prologue;
    Economy::Shop shop;
    Economy::Coin coins[3]{};
    int markFlashes=0;
    Point2 markPoint{};
    int relicMask=-1;
    HeroAnimation::Player heroAnimation;
    Interactive::State interactives;
    int checkpoint = Ruins::Spring, flags = 0;
    std::set<int> visits;
    std::vector<unsigned char> defeated;
    Fauna::Field wild{0};
    Rope::Line rope;
    int bridgeAge=0, ropeNote=0, gateAge=0;
    bool visited(int id) const { return visits.count(id) != 0; }
    int banner=0, bellKick=0, bellCooldown=0;
    int timer = 0, note = 0, toast = 0, toastSpan=300;
    bool airborne = false, dashed = false;
    int specialSite=-1, memory=0, hatchOpening=0;
    bool pilgrimGift=false, chamberAttempt=false;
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
    void refreshEconomy(){
        relicMask=0;
        for(int i:{Economy::Leaf,Economy::Sword,Economy::Cloak,Economy::Reel,Economy::Vane,
                   Economy::Lens,Economy::Anchor,Economy::Seed})
            if(Economy::items[i].relic ? Economy::equipped(journal,i) : Economy::owned(journal,i))
                relicMask |= 1<<i;
    }
    bool uses(int i) const {return relicMask>=0 && (relicMask & (1<<i));}
    int healthFragments() const {
        const auto &e=journal.events;
        return int(e.count(Economy::healthFragments[0])||e.count(Rope::canalLoot))+
               int(e.count(Economy::healthFragments[1])||e.count(Special::chamber))+
               int(e.count(Economy::healthFragments[2])||(flags&Ruins::Feather));
    }
    int lumeFragments() const {
        const auto &e=journal.events;
        return int(e.count(Economy::lumeFragments[0])||e.count(Rope::springLoot))+
               int(e.count(Economy::lumeFragments[1])||e.count(Special::items[Special::Sino].claimed))+
               int(e.count(Economy::lumeFragments[2])||(flags&Ruins::Clasp));
    }
    void abilities(Combat &c, Motion &m) {
        const auto found = known();
        m.flags = flags;
        m.powers = Abilities::resolve(found,journal.current.inactive());
        if (c.lab.allAbilities) m.powers |= Abilities::moves;
        m.twinDash = m.knows(Abilities::DoubleDash);
        m.swift = m.knows(Abilities::Wind);
        c.life.quick = m.knows(Abilities::Glass);
        c.life.reserve = Progression::maxLume(found)+int(journal.events.count(Rope::springLoot))+
                         int(lumeFragments()==3);
        m.airControl=uses(Economy::Leaf)?1.08f:1.f;
        m.landRecovery=uses(Economy::Vane)?0.9f:1.f;
        m.recoilTicks=uses(Economy::Cloak)?24:26;
        rope.retract=uses(Economy::Reel)?1.15f:1.f;
        m.ropeControl=uses(Economy::Anchor)?1.08f:1.f;
        c.fineEdge=uses(Economy::Sword);
        c.seedRelic=uses(Economy::Seed);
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
        if(power==Abilities::Rope){
            if(!journal.commit(checkpoint,flags,journal.current.story(),learned|power,journal.current.inactive())){
                announce("Falha ao salvar a corda. Tente novamente.");
                return;
            }
        }
        learned |= power;
        abilities(c,m);
        reveal(c,power);
        if(power!=Abilities::Rope)store(m);
    }
    bool reward(Combat &c, Motion &m, int bit, const char *text,
                unsigned marks=0,const char *fragment=nullptr) {
        if (flags & bit) return false;
        const auto prior = known();
        const unsigned balance=journal.marks;
        flags |= bit;
        if(fragment){
            Economy::earn(journal,marks);
            if(!remember({fragment})){
                journal.marks=balance; flags&=~bit;
                announce("Falha ao salvar a descoberta. Tente novamente.");
                return false;
            }
            markPoint={m.x,m.y-125};markFlashes=26;
        }
        abilities(c, m);
        announce(text);
        const auto unlocked = Abilities::resolve(known()) & ~Abilities::resolve(prior);
        // A single discovery card is shown. Its title names the enabling technique
        // whenever one event also awards an upgrade or a charm.
        constexpr Abilities::Mask techniques = Abilities::moves;
        reveal(c,unlocked & techniques ? unlocked & techniques : unlocked);
        c.sounds |= Vitality::Mend;
        if(!fragment)store(m);
        return true;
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
    int crossing=0, link=-1, departure=-1, origin=-1;
    struct Edge {int site=-1, weight=0;const Ruins::Point *point=nullptr;};
    Edge edge(const Motion &m) const {
        if(crossing && !leaving && origin>=0)
            return {origin,int(128*Motion::ease(float(crossing)/Crossing::fadeIn)),nullptr};
        if(auto p=Crossing::approach(m,flags,&journal.events,-1,false))
            return {p->target,Crossing::influence(*p,m),p};
        return {};
    }
    Ruins::Side direction=Ruins::Inside;
    int blendTime()const {return crossing?0:fade;}
    Block arena[Ruins::Level::maxBlocks + 5];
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
        auto p = journal.current.revision?restPoint(checkpoint):level(checkpoint).find(Start);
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
        m.x = a->x - dx + 28;
        c.boss.shortIntro=journal.events.count(Guardian::seen);
        if(journal.events.count(Guardian::defeated)){
            c.boss.waiting=false;
            c.boss.hp=0;
            c.boss.state=Guardian::Gone;
        }
        m.y = a->y - dy;
        c.boss.x = b->x - dx;
        c.boss.y = b->y - dy;
        c.boss.coreX=c.boss.x;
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
        shop={};
        for(auto &coin:coins)coin={};
        markFlashes=0;
        refreshEconomy();
        specialSite=Special::group(id);
        memory=hatchOpening=0;
        pilgrimGift=chamberAttempt=false;
        auto life = c.life;
        auto &l = level(id);
        if (defeated.size() != world().levels.size()) defeated.resize(world().levels.size(), 0);
        wild=Fauna::Field(0);
        rope={};
        bridgeAge=journal.events.count(Rope::bridge)?72:0;
        gateAge=sealOpen()?42:0;
        ropeNote=0;
        if (battle)
            fight(c, m, l);
        else {
            c.restart(m, false);
            m.terrain = {l.count, l.blocks};
            m.mapW = l.w;
            m.mapH = l.h;
            m.cameraW = l.prologue>=0?Prologue::viewW:Motion::viewW;
            m.cameraH = l.prologue>=0?Prologue::viewH:Motion::viewH;
            m.x = x;
            m.y = y;
            m.face = x > l.w - 500 ? -1 : 1;
            m.followMap(true,c.lab.movement);
            for(int i=0;i<l.n;++i){
                const auto &p=l.points[i];
                if(p.kind!=CascoSpawn && p.kind!=JuncoSpawn && p.kind!=EsporoSpawn && p.kind!=SentinelSpawn)continue;
                auto species=p.kind==SentinelSpawn?Fauna::Sentinel:p.kind==CascoSpawn?Fauna::Casco:p.kind==JuncoSpawn?Fauna::Junco:Fauna::Esporo;
                auto &enemy=wild.enemies[wild.count];
                enemy=Fauna::Enemy(species,p.x,p.y,x>p.x?1:-1);
                if((defeated[id]&(1u<<wild.count)) || (id==Choir && (flags&Chorus))){
                    enemy.hp=0;enemy.enter(Fauna::Defeated);enemy.age=500;
                    ++wild.cleared;
                }
                ++wild.count;
            }
        }
        if (!refill) {
            life.channel = life.bloom = life.wound = 0;
            life.released = false;
            c.life = life;
        } else {
            int hearts = std::min(int(Vitality::slots),Progression::maxHealth(known())+
                int(journal.events.count(Rope::canalLoot))+int(healthFragments()==3));
            if (c.lab.capacity < hearts)
                c.lab.capacity = hearts;
            c.life.reset(c.lab.capacity);
        }
        m.site = id;
        prologue.enter(x,y);
        if(l.prologue>=0)banner=0;
        heroAnimation = {};
        m.flags = flags;
        interactives.enter(m,flags);
        barriers(m);
        abilities(c, m);
        timer = note = wait = 0;
        visits.insert(id);
        journal.visited=visits;
    }
    bool sealOpen() const {
        return journal.events.count(Rope::crossing)||journal.events.count(Guardian::seen)||
               journal.events.count(Guardian::defeated)||(flags&Ruins::Victory)||
               (journal.current.revision && journal.current.rest==Ruins::Shrine &&
                !(journal.current.powers()&Abilities::Rope));
    }
    void barriers(Motion &m){
        if(m.sanctum) return;
        const auto &l=Ruins::level(m.site);
        const bool wall=interactives.closed();
        const bool hatch=specialSite==Special::Colosso && !journal.events.count(Special::shortcut);
        const auto *gate=gateAge>=42?nullptr:l.find(Ruins::RopeGate);
        const auto *panel=l.prologue==0 && !journal.events.count(Prologue::wall)?l.find(Ruins::PrologueBreakable):nullptr;
        const auto *span=bridgeAge>=72?l.find(Ruins::RopeBridge):nullptr;
        m.terrain={l.count,l.blocks};
        if(hatch || wall || gate || span || panel){
            std::copy_n(l.blocks,l.count,arena);
            int count=l.count;
            if(panel)arena[count++]={panel->x-31,panel->y-240,62,240,false};
            if(wall) arena[count++]=interactives.barrier();
            if(hatch) arena[count++]=Special::hatch;
            if(gate){
                const int raised=int(gate->h*Motion::ease(gateAge/42.f));
                arena[count++]={gate->x-gate->w/2,gate->y-gate->h-raised,gate->w,gate->h,false};
            }
            if(span)arena[count++]={span->x,span->y,span->w,span->h,true};
            m.terrain={count,arena};
        }
    }
    void ropeEvents(Combat &c,Motion &m,bool use) {
        if(ropeNote) --ropeNote;
        const auto &level=Ruins::level(m.site);
        if(rope.tug){
            rope.tug=false;
            if(!journal.events.count(Rope::bridge)){
                if(remember({Rope::bridge})) {bridgeAge=1;announce("A ponte do contrapeso foi solta");}
                else announce("Falha ao salvar o atalho. Puxe novamente.");
            }
        }
        if(bridgeAge>0&&bridgeAge<72&&++bridgeAge==72)barriers(m);
        if(gateAge>0&&gateAge<42){++gateAge;barriers(m);}
        if(m.site==Ruins::Shrine&&!sealOpen()){
            if(rope.used&1 && m.grounded && fabsf(m.y-1184)<5 && m.x>=748 && m.x<=894){
                if(remember({Rope::crossing})) {gateAge=1;barriers(m);announce("O selo do santuário cedeu");}
                else if(!ropeNote){announce("Falha ao salvar o selo. Volte ao apoio.");ropeNote=180;}
            } else if(!ropeNote && m.y>1400 && fabsf(m.x-820)<310){
                announce(m.knows(Abilities::Rope)?"Recolha a corda até o patamar":
                         "A corda está no Átrio do Sino");
                ropeNote=360;
            }
        }
        auto loot=level.find(Ruins::RopeLoot);
        if(!use||!loot||!m.grounded||m.stun||fabsf(m.x-loot->x)>120||fabsf(m.y-loot->y)>4)return;
        const unsigned required=m.site==Ruins::Spring?2:12;
        if((rope.used&required)!=required||journal.events.count(loot->key))return;
        if(!treasure(c,m,loot->key.c_str(),m.site==Ruins::Spring?25:45,
                     m.site==Ruins::Spring?Economy::lumeFragments[0]:Economy::healthFragments[0])){
            announce("Falha ao salvar o depósito. Tente novamente.");return;
        }
        if(m.site==Ruins::Canal){
            if(c.lab.capacity<Vitality::slots)++c.lab.capacity;
            if(c.life.maximum<Vitality::slots){++c.life.maximum;++c.life.hp;}
            updateFragmentHealth(c);
            announce("Pena do aqueduto · 45 Marcas");
        }
        else {abilities(c,m);c.life.add(1);announce("Lume do reservatório · 25 Marcas");}
    }
    bool treasure(Combat &c,Motion &m,const char *key,unsigned value,const char *fragment){
        if(journal.events.count(fragment) || journal.events.count(key))return true;
        const auto balance=journal.marks;
        Economy::earn(journal,value);
        if(!remember({key,fragment})){journal.marks=balance;return false;}
        abilities(c,m);
        markPoint={m.x,m.y-125};
        markFlashes=26;
        return true;
    }
    void updateFragmentHealth(Combat &c){
        if(healthFragments()!=3)return;
        const int count=std::min(int(Vitality::slots),Progression::maxHealth(known())+
                                 int(journal.events.count(Rope::canalLoot))+1);
        if(c.life.maximum<count){
            c.life.hp+=count-c.life.maximum;
            c.life.maximum=c.lab.capacity=count;
        }
    }
    void coinStep(const Motion &m){
        if(markFlashes)--markFlashes;
        for(auto &coin:coins){
            if(!coin.value)continue;
            ++coin.age;
            coin.vy=std::min(580.f,coin.vy+1550*dt);
            float next=coin.y+coin.vy*dt;
            if(coin.vy>0)for(auto b:m.layout())
                if(coin.x>=b.x && coin.x<=b.x+b.w && coin.y<=b.y-30 && next>=b.y-30){
                    next=b.y-30;
                    coin.vy=0;
                }
            coin.y=next;
            if(coin.y>m.mapH+180){coin={};continue;}
            if(coin.age>14 && fabsf(m.x-coin.x)<127 && fabsf(m.y-100-coin.y)<135 &&
               m.clearLine(m.x,m.y-100,coin.x,coin.y)){
                Economy::earn(journal,coin.value);
                markPoint={coin.x,coin.y};markFlashes=26;
                coin={};
            }
        }
    }
    bool remember(std::initializer_list<const char *> states){
        const char *added[4]={};
        int count=0;
        for(auto state:states) if(journal.events.insert(state).second) added[count++]=state;
        if(!count || journal.commit(checkpoint,flags,journal.current.story(),learned,journal.current.inactive()))
            return true;
        for(int i=0;i<count;++i) journal.events.erase(added[i]);
        return false;
    }
    bool specialReward(int place){
        const auto &item=Special::items[place];
        const auto balance=journal.marks;
        if(!journal.events.count(item.claimed))Economy::earn(journal,place==Special::Sino?25:20);
        bool success=place==Special::Peregrinos
            ? remember({item.claimed,item.id,Special::conversation})
            : place==Special::Sino
                ? remember({item.claimed,item.id,Economy::lumeFragments[1]})
                : remember({item.claimed,item.id});
        if(!success)journal.marks=balance;
        if(success) announce(item.entry.name);
        return success;
    }
    void store(Motion &m) {
        if(Ruins::prologueRoom(m.site)>=0)
            for(int i=0;i<Prologue::Count;++i)
                if(prologue.acted&(1u<<i))journal.events.insert(Prologue::learned[i]);
        m.flags = flags;
        failed = !journal.commit(checkpoint,flags,journal.current.story(),learned,journal.current.inactive());
        notice = failed ? 360 : 124;
    }
    void travel(int id, int x, int y, bool refill = false, bool battle = false) {
        crossing=0; link=departure=origin=-1;
        destination = id;
        entrance = x;
        elevation = y;
        restoring = refill;
        leaving = true;
        duel = battle;
        fade = 1;
    }
    void stepPrologue(Combat &c,Motion &m,Input in,bool use,int oldLaunches){
        using namespace Prologue;
        const auto &l=Ruins::level(m.site);
        const int room=l.prologue;
        auto &s=prologue;
        const unsigned priorLessons=s.acted;
        if(fabsf(m.vx)<14 && m.grounded)++s.idle;
        else s.idle=0;
        if(fabsf(m.x-s.originX)>36)s.complete(Move);
        if(m.launches!=oldLaunches)s.complete(Jump);
        if(c.action.active())s.complete(Attack);
        if(c.evading())s.complete(Dodge);
        // Learned controls travel with the ordinary save or the next atomic discovery.
        for(int i=0;i<Prologue::Count;++i)
            if((s.acted&~priorLessons)&(1u<<i))journal.events.insert(Prologue::learned[i]);
        auto nearPoint=[&](int x,int y,int distance){
            return fabsf(m.x-x)<distance && fabsf(m.y-y)<132;
        };
        if(s.breakAge>0)--s.breakAge;
        if(auto p=l.find(Ruins::PrologueBreakable)){
            const auto *key=room==0?wall:pot;
            const int half=room==0?37:46, top=room==0?242:126;
            const bool bladeContact=Interactive::intersects(c.blade,p->x-half,p->y-top,p->x+half,p->y);
            if(c.action.active() && bladeContact && !journal.events.count(key)){
                if(remember({key})){
                    barriers(m);
                    s.breakAge=32;
                    c.burstAt({float(p->x),p->y-(room==0?111.f:38.f)},Combat::Armour,c.action.kind,m.face);
                }
            }
        }
        auto reward=[&](const char *key,unsigned value,const char *message){
            if(journal.events.count(key))return;
            const auto balance=journal.marks;
            Economy::earn(journal,value);
            if(remember({key})){
                markPoint={m.x,m.y-100};markFlashes=26;
                announce(message);
            }else{journal.marks=balance;announce("Falha ao salvar. Tente novamente.");}
        };
        if(room==0 && journal.events.count(wall) && m.grounded && nearPoint(160,1088,72))
            reward(alcove,15,"Relevo do Limiar · 15 Marcas");
        if(room==1 && use && m.grounded && nearPoint(2608,1152,120) && c.action.kind==Cut::None)
            reward(cache,15,"Bolsa do Limiar · 15 Marcas");
        if(room==2 && use && m.grounded && nearPoint(576,1056,72) && c.action.kind==Cut::None)
            reward(inscription,0,"Relevo oculto");
        auto stepEvent=[&](int id,bool hit,int duration,int reset=0){
            auto &age=s.eventAge[id];
            if(age>=0 && age<duration)++age;
            else if(age<0 && hit)age=0;
            else if(reset && age>=duration && !hit)age=-1;
        };
        if(room==0){
            stepEvent(0,nearPoint(752,1088,144),114);
            stepEvent(1,nearPoint(1216,1088,152),216);
        }else if(room==1){
            stepEvent(0,nearPoint(1500,1216,210),236);
            stepEvent(1,nearPoint(2470,1184,90),720,720);
        }else{
            stepEvent(0,nearPoint(608,1056,128),384);
            if(s.reveal<0 && m.grounded && !in.tap && !m.stun && !journal.events.count(seen) && m.x>=2208 && m.x<=2464 && m.y>=736 && m.y<=1058){
                if(remember({seen}))s.reveal=0;
            }
            if(s.reveal>=0){
                if(s.retreat || m.struck || !m.grounded || in.tap || m.x<2080 || m.x>2630){
                    ++s.retreat;
                    s.camera=approach(s.camera,0.f,1.f/38);
                    if(s.camera<=0)s.reveal=336;
                }else{
                    ++s.reveal;
                    s.camera=Motion::ease(s.reveal/72.f)*Motion::ease((336-s.reveal)/90.f);
                }
                if(s.reveal>=336){s.reveal=-1;s.camera=0;}
            }
        }
        int next=-1;
        if(!c.life.channel && !m.stun && !book.open() && !fade && !crossing){
            if(room==0 && s.idle>=144 && m.x<840 && !s.knows(Move,journal.events))next=Move;
            else if(room==0 && nearPoint(736,1088,150) && !s.knows(Jump,journal.events))next=Jump;
            else if(room==1 && nearPoint(432,1216,190) && !s.knows(Attack,journal.events))next=Attack;
            else if(room==1 && m.knows(Abilities::Dash) && !wild.threatens(m) &&
                    nearPoint(1392,1216,170) && !s.knows(Dodge,journal.events))next=Dodge;
            else if(auto seat=l.find(Ruins::Seat)){
                if(nearPoint(seat->x,seat->y,200) && !s.knows(Rest,journal.events))next=Rest;
            }
        }
        s.stepHint(next);
    }
    bool arrivalDue() const {
        return leaving && fade >= (crossing ? Crossing::fadeOut : span-1);
    }
    void cancelTravel(bool notify=true) {
        destination=-1;
        leaving=false;
        link=departure;
        departure=-1;
        if(crossing) {fade=0;crossing=Crossing::fadeIn;}
        else fade=span;
        if(notify) announce("NÃO FOI POSSÍVEL ABRIR A PASSAGEM");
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
        auto p = restPoint(site);
        travel(site, p->x, p->y, true);
    }
    void training(Combat &c, Motion &m) {
        using namespace Ruins;
        crossing=0; link=departure=origin=-1;
        fade = notice = wait = 0;
        leaving = false;
        if (m.site >= 0)
            c.startBoss(m);
        else if (!m.arena) {
            auto p = restPoint(checkpoint);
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
            if (p.kind == Relic && ((l.prologue==1 && journal.events.count(Prologue::cache)) ||
                                    (l.prologue<0 && (flags & Feather))))
                continue;
            if (p.kind == Throne)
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
    bool canRead(const Combat &c,const Motion &m) const {
        return !fade && !wait && !timer && m.site>=0 && !m.sanctum && m.grounded && !m.stun && !m.burst &&
               !c.lab.open && !c.freeze && c.life.alive() && !c.life.channel && c.action.kind==Cut::None && !near(m) &&
               !wild.threatens(m);
    }
    int encounter(const Combat &c,const Motion &m) const {
        return canRead(c,m)?book.closest(m,journal.current.story()):-1;
    }
    Special::Action specialNear(const Combat &c,const Motion &m) const {
        using namespace Special;
        if(specialSite<0 || !canRead(c,m)) return None;
        Special::Action pick=None;
        float dist=101;
        for(const auto &a:anchors){
            if(a.place!=specialSite || fabsf(m.y-a.y)>5 ||
               (a.action==Memory && (!journal.events.count(seen) || journal.events.count(items[Sino].claimed))) ||
               (a.action==Winch && journal.events.count(shortcut)) ||
               (a.action==Diary && !journal.events.count(conversation))) continue;
            float dx=fabsf(m.x-a.x);
            if(dx<dist && m.clearLine(m.x,m.y-96,a.x,a.y-96)){dist=dx;pick=a.action;}
        }
        return pick;
    }
    bool useSpecial(Special::Action target,Motion &m) {
        using namespace Special;
        switch(target){
        case Inscription:
            if(remember({seen})) {memory=duration; announce(present);}
            else announce("Falha ao salvar. Tente novamente.");
            return true;
        case Memory:
            if(!specialReward(Sino)) announce("Falha ao salvar. Tente novamente.");
            return true;
        case Relic:
            if(!journal.events.count(items[Colosso].claimed)){
                if(!specialReward(Colosso)) announce("Falha ao salvar. Tente novamente.");
            }else book.startLocal(names[Colosso],inside,1);
            return true;
        case Winch:
            if(remember({shortcut})){
                barriers(m);
                hatchOpening=96;
                announce("A passagem inferior está aberta.");
            }else announce("Falha ao salvar. Tente novamente.");
            return true;
        case Pilgrim:
            pilgrimGift=!journal.events.count(conversation);
            book.startLocal("Peregrino",pilgrim,pilgrimGift?4:3);
            return true;
        case Diary:
            book.startLocal("Diário de viagem",diary,flags&Ruins::Victory?3:flags&(Ruins::Clasp|Ruins::Chorus)?2:1);
            return true;
        default: return false;
        }
    }
    int vendorNear(const Combat &c,const Motion &m) const {
        if(!canRead(c,m))return -1;
        for(int i=0;i<Economy::merchantCount;++i){
            const auto &v=Economy::vendors[i];
            if(v.site==m.site && fabsf(m.x-v.x)<157 && fabsf(m.y-v.y)<6 &&
               m.clearLine(m.x,m.y-110,v.x,v.y-110))return i+4;
        }
        return -1;
    }
    int shopAccess() const {
        return ((flags & Ruins::Clasp)?1:0) | (journal.events.count(Rope::canalLoot)?2:0) |
               ((known()&Abilities::Rope)?4:0);
    }
    void openShop(int seller){
        shop={}; shop.seller=seller;
        book.market=true;
    }
    void shopInput(Tale::Command cmd){
        if(cmd.cancel || (cmd.back && !shop.confirm)){
            shop={}; book.market=false; book.clock=0; return;
        }
        if(cmd.back || (shop.confirm && (cmd.up || cmd.down))){shop.confirm=false;return;}
        const int rows=Economy::offers(shop.seller);
        if(cmd.up || cmd.down){
            shop.row=(shop.row+rows+(cmd.up?-1:1))%rows;
            shop.status=nullptr;
        }
        if(!cmd.confirm)return;
        const int id=Economy::offer(shop.seller,shop.row);
        const bool owned=Economy::owned(journal,id);
        if(!owned && !shop.confirm){shop.confirm=true;return;}
        shop.confirm=false;
        const bool equipped=Economy::equipped(journal,id);
        switch(Economy::transact(journal,checkpoint,flags,learned,id,shopAccess(),owned)){
        case Economy::Done: refreshEconomy(); shop.status=owned?(equipped?"Relíquia guardada":"Relíquia equipada"):"Aquisição registrada";break;
        case Economy::Locked: shop.status="Ainda não disponível";break;
        case Economy::Sold: shop.status="Adquirido · estoque esgotado";break;
        case Economy::Poor: shop.status="Marcas insuficientes";break;
        case Economy::Full: shop.status="Dois encaixes ocupados";break;
        case Economy::Failed: shop.status="Falha ao salvar. Tente novamente.";break;
        }
    }
    // Called once per input poll, not once per physics substep.
    bool interact(const Combat &c,Motion &m,Tale::Command cmd,bool use,int steps) {
        book.tick(steps);
        if(book.market){shopInput(cmd);return true;}
        if (book.open()) {
            if(!cmd.cancel && !cmd.back && cmd.up && book.npc>=0 && book.record<0 &&
               Economy::offers(book.npc) && (!book.last() || !book.line().count)){
                openShop(book.npc);return true;
            }
            if(m.site<0 || fade || (book.npc>=0 && Tale::people[book.npc].site!=m.site))
                cmd.cancel=true;
            if(pilgrimGift && book.local && cmd.confirm && !cmd.cancel && !cmd.back && book.page+1==book.pages &&
               !specialReward(Special::Peregrinos)){
                book.failure=true;
                return true;
            }
            book.input(cmd,journal,checkpoint,flags);
            if(!book.local) pilgrimGift=false;
            for(int i=0;i<steps && (heroAnimation.state==HeroAnimation::Interact || heroAnimation.weave);++i)
                heroAnimation.advance(m,c,{},false,true);
            return true;
        }
        if(cmd.cancel) return false;
        if(cmd.log && cmd.down && Ruins::prologueRoom(m.site)>=0 && !fade && !wait && !c.lab.open){
            prologue.reoffer=!prologue.reoffer;
            prologue.acted=0;
            announce(prologue.reoffer?"Dicas de controle reativadas":"Dicas de controle restauradas");
            return true;
        }
        if(cmd.log && !fade && !wait && !timer && !c.lab.open && m.site>=0 && !m.sanctum && c.life.alive()) {
            book.input(cmd,journal,checkpoint,flags);
            return true;
        }
        if(!use) return false;
        int k=encounter(c,m);
        if(k<0){
            const int seller=vendorNear(c,m);
            if(seller>=0){openShop(seller);heroAnimation.advance(m,c,{},true,true);return true;}
            if(!useSpecial(specialNear(c,m),m)) return false;
        }else book.start(k,journal,checkpoint,flags);
        heroAnimation.advance(m,c,{},true,true);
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
            c.step(m,in,cut);
            if(m.sanctum&&c.boss.state==Guardian::Gone&&fabsf(m.x-c.boss.coreX)<80)
                c.boss.coreTaken=true;
            return;
        }
        abilities(c,m);
        if (discovery) --discovery;
        if(memory && --memory==390) announce(Special::past);
        if(hatchOpening) --hatchOpening;
        if(crossing && leaving){
            if(++fade<=Crossing::fadeOut)return;
            float vx=m.vx,vy=m.vy,clock=m.time;
            float screenX=(m.x-m.cam)/m.cameraW,screenY=(m.y-m.camY)/m.cameraH;
            auto animation=heroAnimation;
            origin=m.site;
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
            heroAnimation=animation;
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
            m.followMap(true,c.lab.movement);
            // Align the cross-axis with the departure view, limited to nearby
            // framing and the valid camera bounds of the destination.
            if(direction==Left||direction==Right)
                m.camY=m.followY=limit(limit(m.y-screenY*m.cameraH,m.camY-190,m.camY+190),0,fmaxf(0,m.mapH-m.cameraH));
            else
                m.cam=m.followX=limit(limit(m.x-screenX*m.cameraW,m.cam-190,m.cam+190),0,fmaxf(0,m.mapW-m.cameraW));
            return;
        }
        if(crossing && !--crossing) origin=-1;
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
        const int oldLaunches=m.launches;
        const int cleared=wild.cleared;
        const bool readyRope=!m.sanctum&&!book.open()&&!c.freeze;
        if(readyRope)rope.prepare(m,in,c,cut,level(m.site),wild);
        const bool frozen=c.freeze>0;
        c.step(m,in,cut,m.sanctum?nullptr:+[](void *ctx,Combat &combat,Motion &hero,Blade blade){
            auto &field=*static_cast<Fauna::Field *>(ctx);
            field.tick(combat,hero,blade);
        },&wild);
        if(!frozen && !m.sanctum && c.life.alive() && level(m.site).prologue>=0)
            stepPrologue(c,m,in,use,oldLaunches);
        if(readyRope) {
            rope.step(m,in,wild);
            ropeEvents(c,m,use);
        }
        if(!frozen&&!book.open()&&!m.sanctum&&c.life.alive()&&interactives.step(m,c,&c.feedback)){
            flags|=Discovered;
            barriers(m);
            store(m);
        }
        if (!c.life.alive()) {
            if (c.life.fallen >= 176)
                retry(c, m);
            return;
        }
        if (m.sanctum) {
            auto &boss=c.boss;
            if(!boss.waiting&&boss.state==Guardian::Stalk&&!boss.shortIntro&&
               !journal.events.count(Guardian::seen)&&!boss.saveRetry){
                if(!remember({Guardian::seen}))boss.saveRetry=120;
            }
            if(boss.state==Guardian::Gone) {
                if(!journal.events.count(Guardian::defeated)&&!boss.saveRetry&&
                   !remember({Guardian::defeated}))boss.saveRetry=120;
                if(!boss.coreTaken && fabsf(m.x-boss.coreX)<83 && fabsf(m.y-boss.y)<158 && !boss.saveRetry) {
                    const int prior=flags;
                    flags|=Victory;
                    if(remember({Guardian::defeated,Guardian::core})){
                        boss.coreTaken=true;
                        abilities(c,m);
                        announce("NÚCLEO DA NASCENTE");
                        c.sounds|=Guardian::Toll;
                    } else {flags=prior;boss.saveRetry=120;}
                }
                if(m.x>2628 && journal.events.count(Guardian::defeated)) {
                    auto p=level(Shrine).find(Throne);
                    travel(Shrine,p->x+188,p->y);
                }
            }
            return;
        }
        if(m.site==Shrine && gateAge>=42 && sealOpen() && !journal.events.count(Guardian::core)) {
            const auto *threshold=level(Shrine).find(Throne);
            if(threshold && m.x>=threshold->x+24 && fabsf(m.y-threshold->y)<65 && m.vx>20) {
                checkpoint=Shrine;
                travel(Shrine,threshold->x,threshold->y,false,true);
                return;
            }
        }
        if(specialSite==Special::Colosso && !chamberAttempt && m.grounded && m.x>5040 && m.x<5430 &&
           fabsf(m.y-3952)<4){
            chamberAttempt=true;
            if(!journal.events.count(Special::chamber)){
                if(remember({Special::chamber})) announce(Special::inside[0]);
                else announce("Falha ao salvar. Tente novamente ao retornar.");
            }
        }
        challenges(c, m);
        auto &dead = defeated[m.site];
        for(int i=0;i<wild.count && i<3;++i) {
            const auto &enemy=wild.enemies[i];
            if(enemy.alive() || (dead&(1u<<i)))continue;
            dead|=1u<<i;
            if(enemy.age<20)coins[i]={enemy.x,enemy.y-75,-120,0,enemy.species==Fauna::Sentinel?3:3+int(enemy.species)};
        }
        if(!frozen&&c.life.alive())coinStep(m);
        if(m.knows(Abilities::Echo) && wild.cleared>cleared)c.life.add(2*(wild.cleared-cleared));
        if (m.site == Choir && !(flags & Chorus) && wild.count && wild.cleared==wild.count) {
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
            if(level(m.site).prologue>=0)prologue.complete(Prologue::Rest);
            std::fill(defeated.begin(), defeated.end(), 0);
            c.life.reset(c.lab.capacity);
            abilities(c, m);
            c.life.add(m.knows(Abilities::Well) ? c.life.reserve : 2);
            c.sounds |= Vitality::Mend;
            store(m);
            break;
        case Crest:
        case Relic: {
            if(level(m.site).prologue==1)break;
            const bool garden=m.site==Garden;
            if(reward(c,m,p->kind==Crest?Plume:Feather,garden?"Pena do Jardim · 20 Marcas":"PENA   MAIS UMA VIDA",
                      garden?20:0,garden?Economy::healthFragments[2]:nullptr)){
                if(c.lab.capacity<Vitality::slots)++c.lab.capacity;
                c.life.reset(c.lab.capacity);
                updateFragmentHealth(c);
                abilities(c,m);
            }
            break;
        }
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
                store(m);
                c.sounds |= Vitality::Gather;
                break;
            }
            reward(c, m, p->lock,
                   p->lock == Clasp  ? "PRESILHA   SANTUARIO ABERTO"
                   : p->lock == Gate ? "ESCADA   ATRIO E PONTE"
                                     : "RAIZES   JARDIM E PONTE",
                   m.site==Archive && p->lock==Clasp?20:0,
                   m.site==Archive && p->lock==Clasp?Economy::lumeFragments[2]:nullptr);
            c.sounds |= p->lock == Clasp ? int(Guardian::Toll) : int(Vitality::Gather);
            break;
        default:
            break;
        }
    }
};
