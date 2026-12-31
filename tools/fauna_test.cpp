#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../fauna_range.h"
#include <cassert>

using namespace Fauna;

static void readAttack(Species species,int direction) {
    Trial t;
    t.reset();
    auto &m=t.motion;
    auto &field=t.field;
    for(auto &other:field.enemies) {other.hp=0;other.state=Defeated;}
    auto &e=field.enemies[species];
    e=Enemy(species,1190,ground,direction);
    const float distance=species==Casco?166:species==Junco?287:420;
    m.x=e.x+direction*distance;
    m.followMap(true);
    m.powers=0;
    t.combat.lab.stop=0;
    bool warning=false,active=false,recovery=false,air=false,projectile=false;
    for (int i=0;i<340 && !recovery;++i) {
        const int hp=t.combat.life.hp;
        const auto before=e.state;
        const auto shot=field.seed.life;
        t.step({},Cut::None);
        warning|=e.state==Windup;
        air|=!e.floor;
        active|=e.state==Active;
        recovery|=e.state==Recover && active;
        projectile|=field.seed.life>0;
        if(t.combat.life.hp<hp)
            assert(before==Active || e.state==Active || shot>0);
        if(e.committed()) assert(e.face==direction);
    }
    assert(warning && active && recovery);
    assert(air==(species==Junco) && projectile==(species==Esporo));
    if (species!=Esporo) assert(t.combat.life.hp==t.combat.life.maximum-1);
}

static void noWallDamage() {
    constexpr Block wall[]={{0,1240,2400,300,false},{870,850,50,390,false}};
    Motion m;
    m.mapW=2400;m.terrain={2,wall};m.x=1050;m.y=1240;
    Field f;
    Combat c;
    f.seed.at={790,1125};
    f.seed.velocity={835,0};
    f.seed.life=109;
    for(int i=0;i<100;++i) f.moveSeed(m,c);
    assert(!f.seed.life && c.life.hp==c.life.maximum);
    const float wallX=f.seed.impact.x;
    assert(wallX>850 && wallX<875);
    f.seed.at={1000,1125};
    f.seed.velocity={835,0};
    f.seed.life=109;
    for(int i=0;i<100;++i) f.moveSeed(m,c);
    assert(!f.seed.life && c.life.hp==c.life.maximum-1);
}

static void footSafety() {
    constexpr Block ledge[]={{0,1240,250,100,false},{400,1350,500,100,false}};
    Motion m;
    m.mapW=1000;m.terrain={2,ledge};
    Enemy e(Junco,187,1240,1);
    assert(!e.safeLeap(m));
    assert(!e.moving(m,2,true) && e.x==187);
    m.x=2500;
    m.cam=2000;
    Field f;
    e.enter(Windup);
    f.enemy(e,m,true,true);
    assert(e.state==Recover && !f.seed.life);
}

static void realHits(Species species) {
    Trial t;
    t.reset();
    for(auto &other:t.field.enemies) {other.hp=0;other.state=Defeated;}
    auto &e=t.field.enemies[species];
    t.combat.lab.stop=0;
    t.motion.x=860;t.motion.face=1;t.motion.powers=0;
    e=Enemy(species,1040,ground,-1);
    const int max=e.hp;
    auto &c=t.combat;
    for(int i=0;i<max;++i) {
        // Start each attempt at sword distance, leaving enemy reaction and production damage intact.
        t.motion.x=e.x-162;
        t.motion.face=1;
        t.step({},Cut::Across);
        for(int k=0;k<25;++k)t.step({},Cut::None);
        assert(e.hp==max-i-1);
        for(int k=0;k<13;++k)t.step({},Cut::None);
    }
    assert(t.field.cleared==1 && !e.alive() && !e.active() && e.state==Defeated);
    int defeats=0;
    for(int i=0;i<t.field.cueCount;++i) defeats+=t.field.cues[i].clip==e.profile().death;
    assert(defeats==1);
}

int main() {
    assert(!SDL_Init(0) && Ruins::world().load(nullptr));
    static Pack pack;
    static Sound sound;
    assert(pack.load() && sound.load());
    for(auto species:{Casco,Junco,Esporo}) {
        for(int direction:{-1,1})readAttack(species,direction);
        realHits(species);
    }
    noWallDamage();
    footSafety();
    Trial t;
    t.reset();
    sound.practice(t.motion,t.combat);
    auto n=sound.mixer.started[Audio::CombatFx];
    t.field.emit(snd_casco_alert_gravel,{t.motion.x,t.motion.y-110},.8f);
    t.field.emit(snd_saltador_launch,{t.motion.x+140,t.motion.y-115},.8f);
    t.field.emit(snd_esporideo_seed_release,{t.motion.x+350,t.motion.y-115},.8f);
    pack.listen(sound,t.motion,t.field);
    pack.listen(sound,t.motion,t.field);
    assert(sound.mixer.started[Audio::CombatFx]==n+3 && !t.field.cueCount);
    int16_t mixed[4096*2];
    sound.mixFrames(mixed,4096);
    int peak=0;
    for(int n:mixed) peak=std::max(peak,std::abs(n));
    assert(peak>180 && peak<32767);
    printf("3 espécies: ambos os lados, dano, derrota, bordas, câmera, projétil e áudio OK. Pico: %d/32767\n",peak);
}
