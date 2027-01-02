#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "ruins_route.h"
#include <cassert>
#include <chrono>

static SurfaceGraph graphs[Ruins::Count];
static Room scene;
static unsigned full[width*height],half[width*height/4];
static bool video=false;
static unsigned ticks=0,rendered=0;
static double total=0,maxFrame=0;

static void observe(const Expedition &x){
    if(!video||ticks++%2||x.j.fade>=Journey::span-6)return;
    const auto start=std::chrono::steady_clock::now();
    scene.explore(full,x.m,x.c,x.j);
    const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    total+=ms;maxFrame=std::max(maxFrame,ms);++rendered;
    for(int j=0;j<height;j+=2)for(int i=0;i<width;i+=2)half[j*width/4+i/2]=full[j*width+i];
    assert(fwrite(half,sizeof half,1,stdout)==1);
}

int main(int argc,char **argv){
    using namespace Ruins;
    assert((argc==2||argc==3)&&!SDL_Init(0)&&world().load(nullptr));
    video=argc==3;
    if(video)assert(scene.init("assets/motion.bin")&&Interface::kit().load());
    graphs[Spring].build(level(Spring));graphs[Bell].build(level(Bell));
    Expedition e(graphs,argv[1]);
    auto &j=e.j;auto &m=e.m;auto &c=e.c;
    auto press=[&](float axis=0,bool up=false,bool cord=false,bool use=false){
        Input in{};in.axis=axis;in.up=up;in.rope=cord;
        e.tick(in,Cut::None,use);
    };
    auto pause=[&](int time){while(time--)press();};
    auto enter=[&](int site,int x,int y){
        j.enter(c,m,site,x,y,true);j.fade=0;press();
    };
    auto shot=[&](float aimX,bool aimUp,float axis,int release,int duration){
        press(aimX,aimUp,true);
        for(int i=0;i<duration;++i){
            press(i<release?axis:0,true,i==release);
            if(j.rope.phase==Rope::Swing)
                assert(j.rope.length>=Rope::minLength&&j.rope.length<=Rope::reach);
        }
    };
    if(m.site!=Spring){
        auto start=level(Spring).find(Start);
        j.checkpoint=Spring;
        enter(Spring,start->x,start->y);
    }
    assert(!m.knows(Abilities::Rope));
    press(0,true,true);assert(j.rope.phase==Rope::Free);
    e.discover(Abilities::Dash);
    const auto *toBell=level(Spring).find(Exit,1);
    assert(toBell&&toBell->target==Bell);
    e.cross(1);
    auto gift=level(Bell).find(RopeGift);
    e.go(gift->x,gift->y);
    e.observe=observe;
    pause(20);
    press(0,false,false,true);
    assert(m.knows(Abilities::Rope)&&j.journal.current.powers()&Abilities::Rope);
    fprintf(stderr,"New game reached the belfry through the original map and collected the rope.\n");
    shot(0,true,0,56,135);
    pause(30);
    assert(j.rope.phase==Rope::Free);
    // Backtracking to the first-room cistern with the permanently learned ability.
    enter(Spring,1030,1408);
    shot(0,true,0,190,230);
    assert(m.grounded&&m.y==992&&(j.rope.used&2));
    e.walk(896,992);
    press(0,false,false,true);
    assert(j.journal.events.count(Rope::springLoot));
    assert(j.journal.marks==25 && j.journal.events.count(Economy::lumeFragments[0]));

    // Both authored canal anchors are used in one visit.
    enter(Canal,4190,2112);
    shot(0,true,.52f,125,210);
    assert((j.rope.used&4)&&m.y==1744);
    e.walk(5030,1744);
    shot(1,false,.38f,113,236);
    assert((j.rope.used&12)==12&&m.y==1632);
    e.walk(6176,1632);
    press(0,false,false,true);assert(j.journal.events.count(Rope::canalLoot));
    assert(j.journal.marks==70 && j.journal.events.count(Economy::healthFragments[0]));
    press(0,false,false,true);assert(j.journal.marks==70);

    enter(Canal,6130,2336);
    press(1,false,true);
    pause(163);
    assert(j.bridgeAge==72&&j.journal.events.count(Rope::bridge));
    const auto *span=level(Canal).find(RopeBridge);
    bool physical=false;
    for(auto b:m.layout())physical|=b.ledge&&b.x==span->x&&b.y==span->y&&b.w==span->w;
    assert(physical);
    enter(Canal,4976,2304);assert(j.bridgeAge==72);
    for(int i=0;i<100 && m.x<5280;++i)press(.82f);
    assert(m.x>=5280 && m.y<=2320);
    fprintf(stderr,"Persistent canal bridge crossed under normal physics.\n");

    // Arrival floors connect both sides of the lower chamber; up and cast
    // use the normal controls. Opening is awarded only upon landing above.
    enter(Shrine,240,1824);
    e.walk(808,1824);
    assert(m.x>806&&m.x<810&&!j.sealOpen());
    shot(0,true,0,210,275);
    assert(m.grounded&&m.y==1184&&j.sealOpen()&&j.gateAge==42);
    for(int i=0;i<130&&!j.leaving;++i)press(.70f);
    assert(j.leaving&&j.destination==Shrine&&j.duel);
    pause(80);
    assert(m.sanctum);

    assert(j.journal.commit(Bell,0,j.journal.current.story(),j.learned,j.journal.current.inactive()));
    Journal restored;
    assert(restored.open(argv[1])&&(restored.current.powers()&Abilities::Rope) && restored.marks==70);
    for(auto key:{Rope::springLoot,Rope::canalLoot,Rope::bridge,Rope::crossing})
        assert(restored.events.count(key));
    j.enterSaved(c,m);e.settle();
    assert(m.site==Bell&&m.knows(Abilities::Rope));
    // A failed directional cast extinguishes its line; no unlock changes.
    enter(Shrine,240,1824);
    press(-1,false,true);pause(55);assert(j.rope.phase==Rope::Free);
    // Damage while hanging cancels the constraint and keeps the player recoverable.
    enter(Shrine,808,1824);
    press(0,true,true);pause(25);assert(j.rope.phase==Rope::Swing);
    m.stun=13;press();assert(j.rope.phase==Rope::Returning);
    pause(40);assert(j.rope.phase==Rope::Free&&c.life.alive());
    enter(Canal,980,2496);
    const int hp=j.wild.enemies[0].hp;
    press(1,false,true);pause(25);
    assert(j.rope.phase==Rope::Pulling && j.rope.enemy==0);
    const float previous=j.wild.enemies[0].x;
    pause(37);
    assert(j.wild.enemies[0].x<previous-25 && j.wild.enemies[0].hp==hp);
    c.life.hp=1;m.immunity=0;
    c.defend(m,1);
    assert(!c.life.alive());
    for(int i=0;i<320&&m.site!=Bell;++i)j.step(c,m,{},Cut::None,false);
    assert(m.site==Bell&&m.knows(Abilities::Rope)&&c.life.alive());
    fprintf(stderr,"PASS: tutorial, two rings, secret, bridge, mandatory upper landing, return, blocked cast, damage, enemy pull, death, checkpoint and save.\n");
    if(rendered)fprintf(stderr,"%u rendered gameplay frames, avg %.2f ms, max %.2f ms\n",rendered,total/rendered,maxFrame);
}
