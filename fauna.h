#pragma once
#include "actor.h"
#include "interativos.h"

namespace Fauna {
struct Frame { int image,end; bool foot; };
struct Clip { Frame frames[4]; int count; bool loop; };
}
#include "fauna_data.h"

namespace Fauna {
enum Species { Casco, Junco, Esporo, Sentinel };
enum State { Idle, Patrol, Alert, Approach, Windup, Launch, Active, Recover, Hurt, Defeated };
struct Profile {
    int hp;
    float pace,pursuit,reach,senses,territory,pixelScale;
    const Clip *idle,*walk,*alert,*windup,*active,*recover,*hurt,*defeat;
    SoundId step,warning,attack,hit,death;
};
// Local sheet indices for the supplied twelve sentinel drawings.
constexpr Clip sentinelIdle={{{0,42,false},{1,84,false}},2,true};
constexpr Clip sentinelWalk={{{2,19,true},{3,38,true}},2,true};
constexpr Clip sentinelAlert={{{0,24,false}},1,false};
constexpr Clip sentinelWindup={{{4,36,false},{5,78,false}},2,false};
constexpr Clip sentinelAttack={{{6,17,false}},1,false};
constexpr Clip sentinelRecover={{{7,78,false}},1,false};
constexpr Clip sentinelHurt={{{8,12,false},{9,36,false}},2,false};
constexpr Clip sentinelDefeat={{{10,24,false},{11,78,false}},2,false};
constexpr Profile profiles[]={
    {4,115,235,211,660,470,.96f,&casco_de_vertente_idle,&casco_de_vertente_walk,&casco_de_vertente_alert,
     &casco_de_vertente_windup,&casco_de_vertente_attack,&casco_de_vertente_recovery,
     &casco_de_vertente_hurt,&casco_de_vertente_defeat,
     snd_casco_step_a,snd_casco_alert_gravel,snd_casco_forelimb_swing,snd_casco_shell_hurt,snd_casco_collapse},
    {2,178,335,351,730,580,.93f,&saltador_idle,&saltador_run,&saltador_alert,&saltador_windup,
     &saltador_lunge,&saltador_land,&saltador_hurt,&saltador_defeat,
     snd_saltador_step,snd_saltador_windup,snd_saltador_launch,snd_saltador_hurt,snd_saltador_defeat},
    {3,70,120,550,780,330,.98f,&esporideo_idle,&esporideo_crawl,&esporideo_alert,&esporideo_windup,
     &esporideo_shoot,&esporideo_recoil,&esporideo_hurt,&esporideo_defeat,
     snd_esporideo_root_step,snd_esporideo_windup,snd_esporideo_seed_release,snd_esporideo_hurt,snd_esporideo_defeat},
    {3,80,155,176,520,220,1.f,&sentinelIdle,&sentinelWalk,&sentinelAlert,&sentinelWindup,&sentinelAttack,
     &sentinelRecover,&sentinelHurt,&sentinelDefeat,snd_casco_step_a,snd_casco_alert_gravel,
     snd_casco_forelimb_swing,snd_casco_shell_hurt,snd_casco_collapse}
};
inline int duration(const Clip &clip) {return clip.frames[clip.count-1].end;}
inline int frameAt(const Clip &clip,int age) {
    int t=clip.loop ? age%duration(clip) : age;
    int k=0;
    while(k+1<clip.count && t>=clip.frames[k].end) ++k;
    return k;
}

struct Enemy {
    Species species=Casco;
    State state=Idle;
    float x=0,y=0,home=0,vx=0,vy=0,aim=0;
    int face=1,age=0,hp=4,walkTime=0,lastFoot=-1,stepBeat=0,readyIn=0,landed=0;
    unsigned swing=0;
    Point2 stoneContact{};
    int stoneAge=0;
    bool floor=true,tagged=false,spent=false;
    Enemy()=default;
    Enemy(Species sp,float px,float py,int direction):
        species(sp),x(px),y(py),home(px),face(direction),hp(profiles[sp].hp) {}
    const Profile &profile() const {return profiles[species];}
    const Clip &clip() const {
        const auto &p=profile();
        switch(state){
        case Patrol: case Approach:return *p.walk;
        case Alert:return *p.alert;
        case Windup:return *p.windup;
        case Launch:return saltador_launch;
        case Active:return *p.active;
        case Recover:return *p.recover;
        case Hurt:return *p.hurt;
        case Defeated:return *p.defeat;
        default:return *p.idle;
        }
    }
    int frame() const {const auto &c=clip();return c.frames[frameAt(c,(state==Patrol||state==Approach)?walkTime:age)].image;}
    void enter(State next) {
        state=next;age=0;
        if (next==Patrol||next==Approach){walkTime=0;lastFoot=-1;}
        if (next==Windup) spent=false;
    }
    bool alive() const {return hp>0;}
    bool committed() const {return state==Windup||state==Launch||state==Active;}
    bool occupies(float gx,const Motion &m) const {
        for(auto b:m.layout()) if (fabsf(y-b.y)<1 && gx>=b.x && gx<=b.x+b.w) return true;
        return false;
    }
    Disc body(int i) const {
        constexpr float xPart[][3]={{-50,1,55},{-53,0,52},{-49,0,59},{-21,9,30}};
        constexpr float hPart[][3]={{78,108,102},{54,71,93},{56,79,121},{53,103,151}};
        constexpr float radii[][3]={{43,64,41},{33,55,43},{34,48,45},{38,49,34}};
        float crouch=species==Junco&&(state==Windup||state==Recover)?16:0;
        return {{x+xPart[species][i]*face,y-hPart[species][i]+crouch},radii[species][i]};
    }
    unsigned hurt(int dir,Cut cut,bool,int damage=1) {
        tagged=true;
        hp=hp>damage ? hp-damage : 0;
        enter(hp ? Hurt : Defeated);
        vx=(cut==Cut::Across ? 175.f : 90.f)*dir;
        if(species==Junco && !floor) vy=fminf(vy,160);
        return 0; // Dedicated sound event is queued from the confirmed state change.
    }
    Blade attack() const {
        if(species==Junco) return {{x+face*49,y-105},{x+face*112,y-89}};
        if(species==Sentinel)return {{x+face*38,y-102},{x+face*125,y-112}};
        const float reach=mix(80,174,Motion::ease(age/7.f));
        return {{x+face*54,y-113},{x+face*reach,y-78}};
    }
    bool active() const {
        return state==Active && !spent && species!=Esporo &&
               (species==Casco || species==Sentinel || (age<duration(saltador_lunge) && !floor));
    }
    bool moving(const Motion &m,float dx,bool ledgeGuard) {
        if(ledgeGuard && floor && !occupies(x+(dx>0?64.f:-64.f),m)) return false;
        constexpr Encounter::FlightProfile bodyShape{0,0,53,60,0,0};
        float next=x+dx,center=y-60;
        const int wall=Encounter::fly(m,{x,center},next,center,bodyShape);
        x=next;
        return !(wall&Encounter::Wall);
    }
    void physics(const Motion &m) {
        if (vx && !moving(m,vx*dt,floor)) vx=0;
        if (floor) return;
        vy=fminf(1050,vy+1680*dt);
        float nextX=x,center=y-60+vy*dt;
        constexpr Encounter::FlightProfile bodyShape{0,0,53,60,0,0};
        int hit=Encounter::fly(m,{x,y-60},nextX,center,bodyShape);
        float feet=center+60;
        if(vy>=0) {
            for(auto b:m.layout())
                if(b.ledge && x+53>b.x && x-53<b.x+b.w && y<=b.y && feet>=b.y) {
                    feet=fminf(feet,b.y);
                    hit|=Encounter::CeilingOrFloor;
                }
            if (hit&Encounter::CeilingOrFloor) floor=true;
        }
        if (hit&Encounter::CeilingOrFloor) vy=0;
        y=feet;
    }
    bool safeLeap(const Motion &m) const {
        // Do not commit across ungrounded ledges. A wall can stop the leap safely.
        return occupies(x+face*153,m) && occupies(x+face*315,m);
    }
};

constexpr Block course[]={
    {0,1240,3570,300,false},{-92,0,92,1540,false},{3570,0,92,1540,false},
    {525,1000,274,28,true},{2110,1070,270,28,true},{2990,1080,110,160,false}
};
constexpr float ground=1240;
struct Field {
    Enemy enemies[3]={{Casco,1020,ground,-1},{Junco,1780,ground,-1},{Esporo,2560,ground,-1}};
    int count=3;
    Field()=default;
    explicit Field(int size):count(size){}
    Enemy *begin(){return enemies;}
    Enemy *end(){return enemies+count;}
    const Enemy *begin()const{return enemies;}
    const Enemy *end()const{return enemies+count;}
    bool committed()const{
        for(const auto &e:*this) if(e.committed())return true;
        return false;
    }
    bool threatens(const Motion &m)const{
        for(const auto &e:*this) if(e.alive() && hypotf(e.x-m.x,e.y-m.y)<585)return true;
        return false;
    }
    struct Seed {
        Point2 at{},velocity{},impact{};
        int life=0,pollen=0,face=1;
    } seed;
    struct AudioCue {SoundId clip;Point2 at;float gain;};
    AudioCue cues[24]{};
    int cueCount=0;
    int cleared=0;
    int rest=0;
    void emit(SoundId id,Point2 at,float gain) {
        if(cueCount<int(sizeof cues/sizeof *cues)) cues[cueCount++]={id,at,gain};
    }
    void fire(const Enemy &e,const Motion &m);
    void moveSeed(Motion &m,Combat &c);
    void enemy(Enemy &e,const Motion &m,bool free,bool playerAlive);
    void tick(Combat &c,Motion &m,Blade blade);
};
}
inline Combat::Material Combat::surface(const Fauna::Enemy &e) {
    return (e.species==Fauna::Casco || e.species==Fauna::Sentinel) ? Armour : e.species==Fauna::Esporo ? Pearl : Shell;
}

namespace Fauna {
inline void Field::fire(const Enemy &e,const Motion &m) {
    const Point2 muzzle{e.x+105*e.face,e.y-111};
    if (seed.life || !m.clearLine(e.x,e.y-111,muzzle.x,muzzle.y)) return;
    seed.at=muzzle;
    seed.face=e.face;
    seed.velocity={e.face*cosf(e.aim)*835,sinf(e.aim)*835};
    seed.life=109;
    emit(snd_esporideo_seed_release,muzzle,.68f);
}
inline void Field::moveSeed(Motion &m,Combat &c) {
    if (seed.pollen) --seed.pollen;
    if (!seed.life) return;
    Point2 next{seed.at.x+seed.velocity.x*dt,seed.at.y+seed.velocity.y*dt};
    Blade segment{seed.at,next};
    bool blocked=false;
    for (auto b:m.layout()) {
        if (Interactive::intersects(segment,b.x-8,b.y-8,b.x+b.w+8,b.y+b.h+8)) {
            blocked=true;
            break;
        }
    }
    const bool contact=!blocked && !m.immunity && touches(segment,m,12) &&
                       m.clearLine(seed.at.x,seed.at.y,m.x,m.y-121);
    seed.at=next;
    if (blocked||contact) {
        seed.impact=next;
        seed.pollen=31;
        seed.life=0;
        emit(snd_esporideo_seed_impact,next,.58f);
        if (contact) c.defend(m,seed.face);
    } else --seed.life;
}
inline void Field::enemy(Enemy &e,const Motion &m,bool free,bool playerAlive) {
    const auto &p=e.profile();
    ++e.age;
    if(e.readyIn) --e.readyIn;
    if(e.landed) --e.landed;
    if(e.stoneAge) --e.stoneAge;
    const float dx=m.x-e.x,dist=fabsf(dx);
    const bool visible=playerAlive && fabsf(m.y-e.y)<250 && dist<p.senses &&
                       Encounter::visible(m,e.x,e.y-90,-62) &&
                       m.clearLine(e.x,e.y-110,m.x,m.y-127);
    const float patrolWidth=e.species==Sentinel?96.f:180.f;
    float walk=0;
    switch(e.state) {
    case Idle:
        e.vx=0;
        if(visible)e.enter(Alert);
        else if(e.age>71)e.enter(Patrol);
        break;
    case Patrol:
        if(visible)e.enter(Alert);
        else if(fabsf(e.x-e.home)>patrolWidth && (e.x-e.home)*e.face>0)e.face=-e.face;
        else walk=e.face*p.pace;
        break;
    case Alert:
        if(dist>40)e.face=dx<0?-1:1;
        if(e.age>=duration(*p.alert)) e.enter(visible?Approach:Idle);
        break;
    case Approach:
        if(!visible || fabsf(e.x-e.home)>p.territory) {
            if(fabsf(e.x-e.home)>patrolWidth) e.face=e.x>e.home?-1:1;
            e.enter(Patrol);
            break;
        }
        if(dist>24) e.face=dx<0?-1:1;
        if(free && !e.readyIn && dist<p.reach && (!seed.life || e.species!=Esporo) &&
           (e.species!=Junco || e.safeLeap(m))) {
            e.enter(Windup);
            e.aim=limit(atan2f(m.y-130-(e.y-111),fmaxf(135,dist-105)),-.5f,.4f);
            emit(p.warning,{e.x,e.y-90},.74f);
        } else if(dist>p.reach*.82f) walk=e.face*p.pursuit;
        break;
    case Windup:
        if (!visible) {
            // An interrupted read never becomes an off-camera hit or shot.
            e.readyIn=32;
            e.enter(Recover);
        } else if(e.age>=duration(*p.windup)) {
            if(e.species==Junco) {
                if(!e.safeLeap(m)) {e.enter(Recover);break;}
                e.enter(Launch);
                e.floor=false;
                e.vx=limit(dist*2.65f,480,740)*e.face;
                e.vy=-406;
                emit(p.attack,{e.x,e.y-74},.72f);
            } else {
                e.enter(Active);
                if(e.species==Esporo) fire(e,m);
                else emit(p.attack,{e.x+e.face*73,e.y-95},.71f);
            }
        }
        break;
    case Launch:
        if(e.floor) e.enter(Recover);
        else if(e.age>=duration(saltador_launch)) {e.state=Active;e.age=0;}
        break;
    case Active:
        if(e.species==Junco) {
            if(e.floor) {
                e.enter(Recover);
                e.landed=19;
                emit(snd_saltador_land,{e.x,e.y},.73f);
            }
        } else if(e.age>=duration(*p.active)) e.enter(Recover);
        break;
    case Recover:
        if(e.age>=duration(*p.recover)) {
            e.readyIn=e.species==Sentinel?48:38;
            e.enter(visible?Approach:Idle);
        }
        break;
    case Hurt:
        if(e.age>=duration(*p.hurt) && e.floor) {e.readyIn=27;e.enter(Recover);}
        break;
    case Defeated:
        e.age=std::min(e.age,duration(*p.defeat)+60);
        break;
    }
    if(e.state==Hurt || e.state==Defeated) e.vx=approach(e.vx,0,1750*dt);
    else if(e.floor) e.vx=walk;
    const float startX=e.x;
    e.physics(m);
    if(e.state==Patrol && walk && e.x==startX) {e.face=-e.face;e.enter(Idle);}
    if(e.floor && fabsf(e.x-startX)>.15f && (e.state==Patrol||e.state==Approach)) {
        const int frame=frameAt(*p.walk,e.walkTime++);
        if(frame!=e.lastFoot && p.walk->frames[frame].foot) {
            const SoundId id=e.species==Casco?(e.stepBeat++%2?snd_casco_step_b:snd_casco_step_a):p.step;
            emit(id,{e.x,e.y},.39f);
        }
        e.lastFoot=frame;
    }
}
inline void Field::tick(Combat &c,Motion &m,Blade blade) {
    if (rest) --rest;
    for(auto &e:*this) {
        const Enemy old=e;
        bool free=rest==0;
        for(const auto &other:*this)
            if(&other!=&e && other.committed()) free=false;
        enemy(e,m,free,c.life.alive());
        if(c.swingSerial!=e.swing) {e.swing=c.swingSerial;e.tagged=false;}
        if(c.action.active() && e.alive() && m.clearLine(m.x,m.y-115,e.x,e.y-85)) {
            c.strike(e,old,blade);
            if(e.hp<old.hp) {
                emit(e.alive()?e.profile().hit:e.profile().death,{e.x,e.y-88},.73f);
                if(!e.alive()) ++cleared;
            }
        }
        if(old.committed() && !e.committed()) rest=21;
    }
    c.blade=blade;
    for(auto &e:*this) {
        if(!e.active() || m.immunity || !Encounter::visible(m,e.x,e.y-90,8)) continue;
        const auto range=e.attack();
        if(touches(range,m,e.species==Casco?24:19) && m.clearLine(e.x,e.y-98,m.x,m.y-121) &&
           m.clearLine(range.grip.x,range.grip.y,range.tip.x,range.tip.y)) {
            e.spent=true;
            if(e.species==Casco || e.species==Sentinel) {
                e.stoneContact=Combat::nearest(range,m.x,m.y-105);
                e.stoneAge=20;
            }
            c.defend(m,e.face);
        }
    }
    moveSeed(m,c);
}
}
