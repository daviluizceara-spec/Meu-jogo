#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "../controls.h"
#include <cassert>
#include <chrono>

using namespace Ruins;
static Room scene;
static Journey journey;
static Motion motion;
static Combat combat;
static unsigned full[width*height], half[width*height/4];
static bool record=false;
static unsigned ticks=0;
static std::vector<double> drawTimes;
static void draw(){
    const auto start=std::chrono::steady_clock::now();
    scene.explore(full,motion,combat,journey);
    drawTimes.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
    if(record){
        for(int y=0;y<height;y+=2)
            for(int x=0;x<width;x+=2)half[y*width/4+x/2]=full[y*width+x];
        assert(fwrite(half,sizeof half,1,stdout)==1);
    }
}
static void tick(Input in={},Cut attack=Cut::None,bool use=false){
    // The same directional prefetch, admission, physics and draw used in Game::play.
    if(journey.leaving)scene.stream.request(journey.destination,journey.duel,true);
    else if(auto p=Crossing::approach(motion,journey.flags,&journey.journal.events,journey.link))
        scene.stream.request(p->target,false,true);
    assert(scene.admit(journey,in));
    journey.step(combat,motion,in,attack,use);
    if(++ticks%2==0 && (record || ticks%14==0))draw();
}
static void wait(int n){
    while(n-- > 0)tick();
}
static void at(float target){
    int repeats=0, blocked=0, hold=0;
    while(fabsf(motion.x-target)>26 && repeats<1800){
        const float before=motion.x;
        Input in;
        in.axis=target>motion.x?1:-1;
        // Input only. Jump after a ledge arrests horizontal movement.
        if(blocked>=3 && motion.grounded && !hold && !combat.freeze && !motion.stun){
            in.tap=true;hold=20;blocked=0;
        }
        in.jump=hold>0;
        if(hold)--hold;
        tick(in);
        if(fabsf(motion.x-before)<.35f && !motion.stun && !journey.crossing)++blocked;
        else blocked=0;
        ++repeats;
        if(!combat.life.alive()){
            fprintf(stderr,"Died at %.1f %.1f while aiming %.1f; mobs:",motion.x,motion.y,target);
            for(const auto &e:journey.wild)fprintf(stderr," %.1f,%d",e.x,e.hp);
            fputc('\n',stderr);
        }
        assert(combat.life.alive());
    }
    if(repeats>=1800)fprintf(stderr,"Route stalled at %s %.1f %.1f target %.1f\n",level(motion.site).key.c_str(),motion.x,motion.y,target);
    assert(repeats<1800);
    for(int k=0;k<20;++k)tick();
}
static void switchRoom(int destination,int direction){
    for(int k=0;k<650 && motion.site!=destination;++k){
        Input in;in.axis=direction;
        tick(in);
    }
    if(motion.site!=destination){
        fprintf(stderr,"Transition miss %s -> %s x %.3f y %.3f vx %.2f ground %d fade %d cross %d link %d life %d stun %d\n",
                level(motion.site).key.c_str(),level(destination).key.c_str(),motion.x,motion.y,motion.vx,
                motion.grounded,journey.fade,journey.crossing,journey.link,combat.life.hp,motion.stun);
        for(int i=0;i<level(motion.site).n;++i){
            const auto &p=level(motion.site).points[i];
            if(p.kind==Exit && p.target==destination)
                fprintf(stderr,"Expected gate index=%d center=%d floor=%d width=%d height=%d\n",i,p.x,p.y,p.w,p.h);
        }
    }
    assert(motion.site==destination);
    wait(29);
    assert(!journey.leaving && motion.grounded);
    fprintf(stderr,"Entered %s by walking at %.1f %.1f\n",level(destination).key.c_str(),motion.x,motion.y);
}
static void faceAndHit(int dir){
    Input in;in.axis=float(dir);
    tick(in,Cut::Across);
    wait(49);
}
static void controller(){
#if SDL_VERSION_ATLEAST(2,0,14)
    Controls keys;
    const int id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,SDL_CONTROLLER_AXIS_MAX,
                                          SDL_CONTROLLER_BUTTON_MAX,0);
    assert(id>=0);
    auto *stick=SDL_JoystickOpen(id);
    assert(stick);
    bool show=false,done=false;
    const auto input=[&](){return keys.poll(show,done,&combat.lab);};
    input();
    SDL_JoystickSetVirtualAxis(stick,SDL_CONTROLLER_AXIS_LEFTX,24576);
    assert(input().axis>.5f && keys.padMode);
    SDL_JoystickSetVirtualButton(stick,SDL_CONTROLLER_BUTTON_A,1);
    assert(input().jump);
    SDL_JoystickSetVirtualButton(stick,SDL_CONTROLLER_BUTTON_A,0);
    assert(!input().jump);
    SDL_JoystickSetVirtualButton(stick,SDL_CONTROLLER_BUTTON_X,1);
    input();assert(keys.request==Cut::Across);
    SDL_JoystickSetVirtualButton(stick,SDL_CONTROLLER_BUTTON_X,0);
    input();
    SDL_JoystickSetVirtualButton(stick,SDL_CONTROLLER_BUTTON_DPAD_UP,1);
    input();assert(keys.use);
    SDL_JoystickClose(stick);
    assert(SDL_JoystickDetachVirtual(id)==0);
    fprintf(stderr,"SDL virtual gamepad: axis, Cruz, Quadrado and Cima OK\n");
#endif
}
static void duel(int room){
    constexpr int center=1938;
    journey.enter(combat,motion,room,center,1216,true);
    journey.fade=0;
    assert(scene.stream.prime(room));
    auto &guard=journey.wild.enemies[1];
    bool hurt=false,defeated=false;
    for(int k=0;k<600 && !defeated;++k){
        Input in;
        const float d=guard.x-motion.x;
        if(fabsf(d)>160)in.axis=d<0?-1:1;
        Cut cut=Cut::None;
        if(!combat.freeze && !motion.stun && fabsf(d)<209 && combat.action.kind==Cut::None){
            in.axis=d<0?-1:1;
            cut=Cut::Across;
        }
        tick(in,cut);
        hurt|=guard.state==Fauna::Hurt;
        defeated=guard.state==Fauna::Defeated;
    }
    if(!defeated)fprintf(stderr,"Vigia duel hp=%d hero=%d x=%.1f,%.1f\n",guard.hp,combat.life.hp,motion.x,guard.x);
    assert(hurt && defeated && combat.life.alive());
    wait(98);
    assert(guard.frame()==11 && !guard.active());
    fprintf(stderr,"Vigia took basic hits and reached defeat pose 11 with the normal attack path\n");
}
int main(int argc,char **argv){
    assert(argc>=2 && SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)==0);
    const bool targeted=!strcmp(argv[1],"--targeted");
    const bool returnOnly=!strcmp(argv[1],"--return");
    record=!targeted && argc==3;
    assert(world().load(nullptr) && world().rooms.size()==13);
    const int p0=world().find("P0_Limiar"),p1=world().find("P1_Passagem"),p2=world().find("P2_Terraco");
    assert(world().start==p0 && level(p1).find(SentinelSpawn) && level(p2).find(SentinelSpawn));
    assert(scene.init("assets/motion.bin") && Interface::kit().load() && scene.stream.prime(p0));
    if(targeted){
        controller();
        duel(p1);
        return 0;
    }
    if(returnOnly){
        for(int x:{2650,2677,2732,2780}){
            journey.enter(combat,motion,p2,x,1056,true);
            journey.fade=0;
            assert(scene.stream.prime(p2));
            switchRoom(Spring,1);at(164);switchRoom(p2,-1);
        }
        return 0;
    }
    journey.begin(combat,motion,argv[1]);
    wait(42);
    assert(motion.site==p0 && motion.grounded && !motion.knows(Abilities::Rope) && !motion.knows(Abilities::Dash));
    wait(170);
    assert(journey.prologue.hint==Prologue::Move);
    at(530);
    faceAndHit(-1);
    assert(journey.journal.events.count(Prologue::wall));
    at(170);wait(55);
    fprintf(stderr,"alcove %.2f %.2f grounded=%d marks=%u toast=%s fade=%d\n",motion.x,motion.y,motion.grounded,journey.journal.marks,journey.message?journey.message:"-",journey.fade);
    assert(journey.journal.marks==15 && journey.journal.events.count(Prologue::alcove));
    at(752);
    wait(120);
    assert(journey.prologue.eventAge[0]>=24);
    auto before=motion.launches;
    Input up;up.jump=up.tap=true;up.axis=1;
    tick(up);
    up.tap=false;
    for(int k=0;k<18;++k)tick(up);
    wait(50);
    assert(motion.launches>before);
    at(1216);assert(journey.prologue.eventAge[1]>=0);
    at(2080);tick({},Cut::None,true);wait(110);
    assert(journey.checkpoint==p0 && journey.journal.current.rest==p0);
    at(2332);
    switchRoom(p1,1);
    assert(journey.wild.count==2);
    for(float x:{404.f,375.f,419.f}){
        if(journey.journal.events.count(Prologue::pot))break;
        at(x);
        wait(35);
        faceAndHit(1);
    }
    assert(journey.journal.events.count(Prologue::pot));
    at(762);
    // Observe the telegraph and receive a genuine sentinel strike.
    int hp=combat.life.hp;
    bool warning=false;
    for(int k=0;k<320 && combat.life.hp==hp;++k){
        warning|=journey.wild.enemies[0].state==Fauna::Windup;
        tick();
    }
    assert(combat.life.hp<hp && warning);
    fprintf(stderr,"Vigia telegraph and damage verified (%d -> %d)\n",hp,combat.life.hp);
    // A missed read can kill the player. Retry must return to the Limiar
    // bench with the optional discoveries already recorded.
    for(int k=0;k<2400 && combat.life.alive();++k){
        Input approach;
        const auto &enemy=journey.wild.enemies[0];
        const float dx=enemy.x-motion.x;
        if(fabsf(dx)>63)approach.axis=dx<0?-1:1;
        approach.tap=motion.grounded && motion.y-enemy.y>23 && k%28==0;
        tick(approach);
    }
    if(combat.life.alive()){
        const auto &e=journey.wild.enemies[0];
        fprintf(stderr,"Retry drill hp=%d player %.1f %.1f enemy %.1f %.1f state=%d\n",combat.life.hp,motion.x,motion.y,e.x,e.y,e.state);
    }
    assert(!combat.life.alive());
    wait(70);
    journey.retry(combat,motion);
    wait(70);
    assert(motion.site==p0 && combat.life.alive() && journey.journal.events.count(Prologue::alcove));
    at(2332);switchRoom(p1,1);
    assert(journey.wild.count==2 && journey.journal.events.count(Prologue::pot));
    // Cross the two optional encounters using ordinary jumps.
    at(675);
    auto dodgeGap=[&](int duration){
        Input in;in.axis=1;in.tap=in.jump=true;
        tick(in); in.tap=false;
        for(int k=1;k<duration;++k){in.jump=k<25;tick(in);}
        wait(14);
    };
    dodgeGap(63);
    at(1545);
    dodgeGap(70);
    at(2582);wait(55);
    assert(journey.prologue.eventAge[0]>=0 && journey.prologue.eventAge[1]>=0);
    tick({},Cut::None,true);wait(25);
    if(!journey.journal.events.count(Prologue::cache))
        fprintf(stderr,"Cache at %.1f %.1f grounded=%d\n",motion.x,motion.y,motion.grounded);
    assert(journey.journal.events.count(Prologue::cache));
    at(2930);
    switchRoom(p2,1);
    assert(journey.wild.count==1);
    at(384);tick({},Cut::None,true);wait(112);
    assert(journey.checkpoint==p2 && combat.life.hp==combat.life.maximum);
    at(576);wait(55);tick({},Cut::None,true);wait(15);
    fprintf(stderr,"Terrace inscription x=%.1f y=%.1f gr=%d moth=%d saved=%zu\n",motion.x,motion.y,motion.grounded,journey.prologue.eventAge[0],journey.journal.events.count(Prologue::inscription));
    assert(journey.journal.events.count(Prologue::inscription) && journey.prologue.eventAge[0]>=0);
    at(992);
    dodgeGap(72);
    at(1775);wait(45);
    at(2382);
    for(int k=0;k<110 && !journey.journal.events.count(Prologue::seen);++k)tick();
    if(!journey.journal.events.count(Prologue::seen))
        fprintf(stderr,"Reveal approach %.1f %.1f ground=%d stun=%d\n",motion.x,motion.y,motion.grounded,motion.stun);
    assert(journey.journal.events.count(Prologue::seen));
    wait(64);
    assert(journey.prologue.camera>0);
    Input interrupt;interrupt.tap=interrupt.jump=true;
    tick(interrupt);wait(100);
    assert(journey.prologue.camera==0 && !journey.leaving);
    at(2630);switchRoom(Spring,1);
    at(164);
    switchRoom(p2,-1);
    at(160);switchRoom(p1,-1);
    at(160);switchRoom(p0,-1);
    Journal reopened;
    assert(reopened.open(argv[1]) && reopened.current.rest==p2 &&
           reopened.events.count(Prologue::alcove) && reopened.events.count(Prologue::pot) &&
           reopened.events.count(Prologue::seen) && reopened.marks>=30);
    assert(reopened.events.count(Prologue::learned[Prologue::Move]) &&
           reopened.events.count(Prologue::learned[Prologue::Jump]) &&
           reopened.events.count(Prologue::learned[Prologue::Attack]));
    std::sort(drawTimes.begin(),drawTimes.end());
    fprintf(stderr,"PASS: 6 directional transitions, alcove, wall, pot, coins, three sentinels, water, fauna, reveal, checkpoint, save. CPU scene p50 %.2f ms p95 %.2f ms (%zu frames)\n",
            drawTimes[drawTimes.size()/2],drawTimes[drawTimes.size()*95/100],drawTimes.size());
}
