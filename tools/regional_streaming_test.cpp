// SDL offscreen replay. Pass an isolated directory produced by world_fixture.py.
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "ruins_route.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#ifdef __linux__
#include <unistd.h>
#endif

using Clock=std::chrono::steady_clock;
static Room scene;
static unsigned pixels[width*height];
static std::vector<double> cold, warm, frameTimes;
static unsigned regional=0, waits=0, traversals=0;
static size_t peak=0;
static double longestWait=0;

static double elapsed(Clock::time_point start){
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
static size_t currentRss(){
#ifdef __linux__
    if(auto file=fopen("/proc/self/statm","r")){
        size_t virtualPages=0, pages=0;
        bool read=fscanf(file,"%zu %zu",&virtualPages,&pages)==2;
        fclose(file);
        if(read) return pages*size_t(sysconf(_SC_PAGESIZE));
    }
#endif
    return 0;
}
static int roomId(int serial){
    char key[32];
    snprintf(key,sizeof key,"teste.sala%02d",serial);
    int id=world().find(key);
    assert(world().contains(id));
    return id;
}
static const Point &door(int id, Side side){
    for(const auto &p:level(id).points) if(p.kind==Exit && p.side==side) return p;
    abort();
}
static void frame(const Motion &m,const Combat &c,const Journey &j){
    auto start=Clock::now();
    scene.explore(pixels,m,c,j);
    frameTimes.push_back(elapsed(start));
    size_t bytes=scene.stream.residentBytes()+scene.stream.stagedBytes();
    assert(bytes<=scene.stream.budget && scene.stream.showing(m.site,m.sanctum));
    peak=std::max(peak,bytes);
}
static void cross(Journey &j, Combat &c, Motion &m, Side side, bool expect=true, bool preload=true){
    auto &p=door(m.site,side);
    int source=m.site;
    auto oldSky=scene.stream.resident.sky.get();
    m.x=level(source).w/2;
    j.step(c,m,{},Cut::None,false);
    m.x=p.x+(side==Left?107:-107);
    m.y=p.y;
    m.grounded=true;
    m.vx=0;
    m.followMap(true);
    unsigned reads=scene.stream.panoramaReads, jobs=scene.stream.jobs;
    auto start=Clock::now();
    if(expect && preload) {
        auto status=scene.stream.request(p.target);
        bool isCold=scene.stream.panoramaReads!=reads;
        while(status==RoomStream::Pending){
            assert(scene.stream.showing(source,false) && elapsed(start)<2000);
            SDL_Delay(1);
            status=scene.stream.request(p.target);
        }
        assert(status==RoomStream::Ready);
        assert(scene.stream.jobs==jobs+(isCold?1:0));
        (isCold?cold:warm).push_back(elapsed(start));
    }
    if(preload) frame(m,c,j);
    else {
        assert(scene.stream.showing(source,false));
        scene.draw(pixels,m,&c,0,true,&j);
    }
    for(int t=0;t<90 && !j.leaving;t++) j.step(c,m,outward(p),Cut::None,false);
    assert(j.leaving && j.destination==p.target);
    while(!j.arrivalDue()) j.step(c,m,{},Cut::None,false);
    assert(m.site==source && scene.stream.resident.sky.get()==oldSky);
    frame(m,c,j);
    assert(std::any_of(pixels,pixels+width*height,
        [](unsigned pixel){return (pixel&0xffffff)>0x202020;}));
    auto boundary=Clock::now();
    while(!scene.admit(j) && j.leaving){
        assert(scene.stream.resident.sky.get()==oldSky && m.site==source && elapsed(boundary)<2150);
        SDL_Delay(1);
    }
    double stayed=elapsed(boundary);
    waits+=stayed>=1.;
    longestWait=std::max(longestWait,stayed);
    if(expect){
        j.step(c,m,{},Cut::None,false);
        assert(m.site==p.target && scene.stream.showing(p.target,false));
        ++traversals;
        regional+=level(source).region!=level(p.target).region;
    }else{
        assert(!j.leaving && m.site==source && !j.visited(p.target));
        assert(scene.stream.resident.sky.get()==oldSky);
    }
    for(int t=0;t<Crossing::fadeIn+2;++t) j.step(c,m,{},Cut::None,false);
    frame(m,c,j);
}
static void printTimes(const char *label,std::vector<double> &samples){
    assert(!samples.empty());
    std::sort(samples.begin(),samples.end());
    printf("%s n=%zu p50=%.3f p95=%.3f max=%.3f ms\n",label,samples.size(),
           samples[samples.size()/2],samples[(samples.size()-1)*95/100],samples.back());
}
int main(int argc,char **argv){
    assert(argc==2 && !SDL_Init(0));
    std::string path=argv[1];
    assert(world().load((path+"/world.ldtk").c_str()));
    assert(world().rooms.size()==36 && world().regions.size()==3);
    for(const auto &r:world().regions) assert(r.rooms.size()==12);
    assert(scene.init("assets/motion.bin"));
    scene.live=true;

    int first=roomId(0), second=roomId(1), other=roomId(35);
    Journey j;
    Motion m;
    Combat c;
    j.begin(c,m,(path+"/streaming-saves").c_str());
    assert(m.site==first && j.visits.size()==1 && scene.stream.prime(first));
    j.fade=0;

    // Missing, corrupt and rejected by the managed budget must all be atomic.
    auto &target=world().levels[second];
    target.panorama="missing.streaming.test";
    cross(j,c,m,Right,false);
    target.panorama="corrupt.streaming.test";
    cross(j,c,m,Right,false);
    target.panorama.clear();
    auto budget=scene.stream.budget;
    scene.stream.budget=scene.stream.residentBytes();
    cross(j,c,m,Left,false);
    scene.stream.budget=budget;
    assert(j.checkpoint==first && j.visits.size()==1);

    // Multiple requested destinations and a cancellation while the decoder owns
    // its candidate. The secondary request is allowed to retry after completion.
    auto jobs=scene.stream.jobs;
    assert(scene.stream.request(other)==RoomStream::Pending);
    assert(scene.stream.request(other)!=RoomStream::Failed);
    assert(scene.stream.jobs==jobs+1);
    scene.stream.request(roomId(12));
    assert(scene.stream.showing(first,false));
    scene.stream.abandon();
    scene.stream.join();
    assert(scene.stream.jobs<=jobs+2 && !scene.stream.stagedBytes());

    // Data-driven custom panorama, shared by two rooms, without a second decode.
    assert(world().load((path+"/streaming.ldtk").c_str()));
    assert(level(first).panorama=="fixture.streaming.test" && level(second).panorama==level(first).panorama);
    j.enter(c,m,first,m.x,m.y,false); // Rebind terrain after the isolated registry reload.
    assert(scene.stream.prime(first));
    auto sky=scene.stream.resident.sky.get();
    cross(j,c,m,Right);
    assert(scene.stream.resident.sky.get()==sky && scene.gallery.active==-1);
    cross(j,c,m,Left);
    assert(scene.stream.resident.sky.get()==sky);

    // Three traversals of the ring in both directions, crossing region borders
    // repeatedly and backtracking without restarting the renderer.
    j.journal.events.insert("teste.comporta");
    j.learn(c,m,Abilities::Dash);
    size_t steady=0;
    for(int lap=0;lap<3;++lap){
        for(int i=1;i<=36;i++) {
            if(lap==0 && i==12){
                auto &panorama=world().levels[roomId(i)].panorama;
                panorama="missing.streaming.test";
                cross(j,c,m,Right,false);
                assert(!j.journal.events.count("descoberta.teste.p11"));
                panorama.clear();
                cross(j,c,m,Right,true,false);
            }else cross(j,c,m,Right);
            assert(m.site==roomId(i%36));
        }
        for(int i=35;i>=0;i--) {
            cross(j,c,m,Left);
            assert(m.site==roomId(i));
        }
        auto rss=currentRss();
        printf("lap %d returning RSS %zu bytes, regional residency %zu bytes\n",lap+1,rss,scene.stream.residentBytes());
        if(lap==0) steady=rss;
        if(rss && steady) assert(rss<=steady+24u*1024*1024);
    }
    assert(j.visits.size()==36 && regional==18 && traversals==218);
    assert(j.journal.events.count("descoberta.teste.p11") && !j.failed);
    assert(scene.stream.panoramaBytes()<=2u*2600*1600*4);
    printf("%u crossings (%u inter-region), %u decode jobs, %u panorama reads\n",
           traversals,regional,scene.stream.jobs,scene.stream.panoramaReads);
    printf("boundary wait >= 1 ms: %u, max %.3f ms; peak regional residency %zu bytes; shared RUI2 sprites %zu bytes\n",
           waits,longestWait,peak,scene.gallery.sharedBytes());
    printTimes("cold request",cold);
    printTimes("warm/same-bank request",warm);
    printTimes("offscreen render, source/fade/destination",frameTimes);
    scene.stream.join();
    SDL_Quit();
}
