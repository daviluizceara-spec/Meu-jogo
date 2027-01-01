#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "../sound.h"
#include <cassert>

static void sweep(Combat &combat) {
    auto &b=combat.boss;
    if(b.state==Guardian::Hurt)b.enter(Guardian::Stalk);
    b.tagged=false;
    combat.action={Cut::Across,1,10,false};
    auto d=b.body(1).center;
    Blade blade{{d.x-45,d.y},{d.x+60,d.y}};
    combat.blade=blade;
    const int before=b.hp;
    combat.strike(b,b,blade);
    combat.strike(b,b,blade);
    assert(b.hp==before-1);
}

int main(int argc,char **argv) {
    using namespace Ruins;
    assert(argc==2&&!SDL_Init(0)&&world().load(nullptr));
    constexpr Guardian::Move moves[]={Guardian::Rush,Guardian::Vault,Guardian::Reap,
                                     Guardian::Spires,Guardian::Missile,Guardian::Area};
    for(int side:{-1,1}) for(int k=0;k<6;++k){
        Guardian b;
        Motion m;
        m.x=b.x+side*(k==0?399:215);
        b.second=k>=3;
        b.waiting=false;
        b.enter(Guardian::Stalk);
        b.count=k%3;
        b.plan(m);
        assert(b.move==moves[k]&&b.face==side);
        bool active=false,rest=false;
        for(int i=0;i<240;++i){
            bool hazards=false;
            b.hazards([&](Blade blade,float radius){
                hazards=true;
                Motion safe=m;safe.x=b.lock+side*480;safe.y=480;
                assert(!touches(blade,safe,radius));
            });
            if(b.state==Guardian::Tell)assert(!hazards);
            active|=hazards;
            rest|=b.state==Guardian::Rest;
            if(rest&&b.state==Guardian::Stalk)break;
            b.step(m);
        }
        assert(active&&rest);
    }
    for(int side:{-1,1}) for(int k=0;k<6;++k) {
        Combat c;
        Motion m;
        c.startBoss(m);
        c.lab.stop=0;
        m.powers=0;
        auto &b=c.boss;
        b.x=1380;
        m.x=b.x+side*(k==0||k==4?395:228);
        b.waiting=false;
        b.second=k>=3;
        b.count=k%3;
        b.plan(m);
        const int windup=b.attackClip().active;
        bool done=false,returned=false;
        for(int i=0;i<260;++i) {
            Input in{};
            in.axis=k==4?0:float(side);
            in.jump=k==4&&i>=windup+1&&i<windup+55;
            in.tap=k==4&&i==windup+1;
            c.step(m,in,Cut::None);
            returned|=b.state==Guardian::Stalk;
            if(returned&&!b.shotLife){done=true;break;}
        }
        if(!done||c.life.hp!=c.life.maximum) fprintf(stderr,"avoidance %d %d, done %d hp %d, x %.0f, y %.0f, tick %d\n",side,k,done,c.life.hp,m.x,m.y,b.age);
        assert(done&&c.life.hp==c.life.maximum);
    }
    {
        constexpr Block obstacle[]={{0,900,2760,500,false},{1330,400,50,500,false}};
        Motion m; m.mapW=2760;m.terrain={2,obstacle};
        Guardian b;b.waiting=false;b.second=true;b.enter(Guardian::Strike);b.move=Guardian::Missile;
        b.shot={1326,745};b.velocity={850,0};b.shotLife=100;
        b.step(m);assert(!b.shotLife);
    }
    Journey j;
    Combat c;
    Motion m;
    assert(j.journal.open(argv[1]));
    auto mark=level(Shrine).find(Throne);
    assert(mark&&canRest(Shrine));
    j.flags=Clasp;
    j.journal.events.insert(Rope::crossing);
    j.enter(c,m,Shrine,mark->x-71,mark->y,true);
    j.fade=0;
    for(int k=0;k<220;++k) {
        Input in{};in.axis=1;
        j.step(c,m,in,Cut::None,false);
        if(m.sanctum)break;
    }
    assert(m.sanctum&&j.checkpoint==Shrine);
    for(int k=0;k<1300&&c.boss.state!=Guardian::Stalk;++k)
        j.step(c,m,{},Cut::None,false);
    assert(c.boss.state==Guardian::Stalk&&j.journal.events.count(Guardian::seen));
    c.lab.stop=0;
    for(int k=0;k<Guardian::maximum/2;++k)sweep(c);
    assert(c.boss.state==Guardian::Fracture&&c.boss.locked()&&!c.boss.shotLife);
    for(int k=0;k<Guardian::change+2&&c.boss.state!=Guardian::Stalk;++k)
        j.step(c,m,{},Cut::None,false);
    assert(c.boss.second&&c.boss.state==Guardian::Stalk);
    for(int k=0;k<Guardian::maximum/2;++k)sweep(c);
    assert(!c.boss.alive()&&c.boss.state==Guardian::Fall&&c.boss.locked());
    for(int k=0;k<Guardian::ending+3;++k)j.step(c,m,{},Cut::None,false);
    assert(c.boss.state==Guardian::Gone&&j.journal.events.count(Guardian::defeated));
    m.x=c.boss.coreX;m.y=c.boss.y;
    j.step(c,m,{},Cut::None,false);
    assert(c.boss.coreTaken&&(j.flags&Victory)&&j.journal.events.count(Guardian::core));
    auto revision=j.journal.current.revision;
    j.step(c,m,{},Cut::None,false);
    assert(j.journal.current.revision==revision);
    Journey reload; Combat nc; Motion nm;
    assert(reload.journal.open(argv[1]));
    reload.enterSaved(nc,nm);
    assert(nm.site==Shrine&&!nm.sanctum&&reload.journal.events.count(Guardian::core));
    static Room scene;
    static Sound sound;
    assert(scene.init("assets/motion.bin")&&scene.stream.prime(Shrine,true));
    assert(sound.load()&&sound.bossClips&&sound.score.source.bossReady);
    sound.score.set(Audio::Score::Guardian,1,1,1);
    int16_t pcm[8192*2];
    sound.mixFrames(pcm,8192);
    sound.score.set(Audio::Score::GuardianCorrupt,1,1,1);
    for(int i=0;i<20;++i)sound.mixFrames(pcm,8192);
    assert(sound.score.lanes[sound.score.foreground].track()==Audio::Score::GuardianCorrupt);
    scene.stream.join();
    puts("Seis padrões espelhados, esquivas com técnicas básicas, projétil bloqueado, 26 golpes, duas fases, recompensa única e checkpoint reaberto.");
}
