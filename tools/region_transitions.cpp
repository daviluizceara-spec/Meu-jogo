// Real 120 Hz simulation, SDL panorama decoder and 60 Hz offscreen renderer.
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "ruins_route.h"
#include <cassert>
#include <chrono>
#include <cstdio>
static Room scene;
static unsigned pixels[width*height];
using Clock=std::chrono::steady_clock;
static double ms(Clock::time_point start){
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
static void capture(int site,int link,int tick){
    char path[64];
    snprintf(path,sizeof path,"%c-%d-%02d.bgra",'A'+site,link,tick);
    FILE *f=fopen(path,"wb");assert(f);
    assert(fwrite(pixels,sizeof pixels,1,f)==1);
    assert(!fclose(f));
}
int main(int argc,char**){
    assert(SDL_Init(0)==0 && world().load(nullptr) && scene.init("assets/motion.bin"));
    for(int i=1;i<Count;i++){
        auto begin=Clock::now();
        scene.stream.request(i);
        scene.stream.join();
        assert(scene.stream.activate(i));
        printf("cold panorama %c %.2f ms\n",'A'+i,ms(begin));
    }
    int directions=0,blocked=0,frames=0,late=0,peak=0;
    std::vector<double> times;
    for(int i=0;i<Count;i++){
        auto &l=level(i);
        for(int k=0;k<l.n;k++){
            auto &p=l.points[k];
            if(p.kind!=Exit)continue;
            bool horizontal=p.side==Left||p.side==Right;
            if(p.target<0||p.lock){
                Journey locked;Motion m;Combat c;
                locked.enter(c,m,i,p.x,p.y,true);
                for(int t=0;t<50;t++)locked.step(c,m,outward(p),Cut::None,false);
                assert(m.site==i&&!locked.leaving);blocked++;
            }
            if(p.target<0)continue;
            for(int variant=0;variant<(horizontal?3:2);variant++){
                Journey j; Motion m; Combat c;
                j.flags=Limit-1;
                int sign=p.side==Left?-1:1;
                j.enter(c,m,i,p.x-(horizontal?sign*107:0),p.y,true);
                c.life.hp=3;
                if(!horizontal && p.side==Bottom && !variant){m.y-=128;m.grounded=false;m.vy=510;}
                if(horizontal && variant==1){m.grounded=false;m.y-=103;m.vy=-260;}
                if(!variant){
                    scene.explore(pixels,m,c,j);
                    assert(scene.gallery.active==Gallery::skyId(i));
                }
                for(int t=0;t<90&&!j.leaving;t++){
                    auto in=outward(p);
                    if(p.side==Bottom&&!variant)in.down=false;
                    if(horizontal&&variant==2)in.dash=t==0;
                    if(p.side==Top&&variant)in.axis=.22f;
                    j.step(c,m,in,Cut::None,false);
                }
                if(!j.leaving)fprintf(stderr,"failed %d %d variant %d %.1f %.1f\n",i,p.id,variant,m.x,m.y);
                assert(j.leaving&&j.destination==p.target);
                auto speed=m.vx;
                double worst=0,handoff=0,wait=0;
                for(int t=0;t<100;t++){
                    if(!variant && t<=Crossing::fadeOut+Crossing::fadeIn && !(t%2)){
                        auto start=Clock::now();
                        scene.explore(pixels,m,c,j);
                        auto dt=ms(start);
                        if(t==Crossing::fadeOut){
                            handoff=dt;
                            assert(std::any_of(pixels,pixels+width*height,
                                [](unsigned pixel){return (pixel&0xffffff)>0x202020;}));
                        }
                        worst=std::max(worst,dt);
                        times.push_back(dt);late+=dt>1000./60;frames++;
                        if(argc>1 && i==Spring && (t==0||t==Crossing::fadeOut||t==Crossing::fadeOut+Crossing::fadeIn))capture(i,p.id,t);
                    }
                    if(j.arrivalDue()){
                        auto start=Clock::now();
                        while(!scene.admit(j)){
                            assert(j.leaving);
                            SDL_Delay(1);
                            scene.explore(pixels,m,c,j);
                            assert(ms(start)<2000);
                        }
                        wait=ms(start);
                    }
                    j.step(c,m,{},Cut::None,false);
                    if(t==Crossing::fadeOut-1){
                        assert(m.site==p.target&&m.x==p.spawn&&m.vx==speed);
                        if(horizontal&&variant==2)assert(m.burst);
                        if(p.side==Bottom)assert(!m.grounded&&m.vy>0);
                        if(p.side==Top)assert(!m.grounded&&m.vy<0);
                    }
                    if(t>=Crossing::fadeOut-1)assert(m.site==p.target&&!j.leaving);
                    for(auto b:m.layout())assert(b.ledge||!m.overlap(b)||m.y<=b.y||m.y-Motion::tall>=b.y+b.h);
                }
                assert(!j.fade&&!j.crossing&&c.life.hp==3);
                if(variant)continue;
                auto &g=scene.gallery;
                assert(g.active==Gallery::skyId(p.target));
                peak=std::max(peak,int(scene.stream.panoramaBytes()));
                printf("%02d %c -> %c handoff %.2f ms max %.2f ms extra lead %.2f ms OK\n",p.id,'A'+i,'A'+p.target,handoff,worst,wait);
                directions++;
            }
        }
    }
    assert(directions==29&&blocked==9);
    // A failed preload must retain the old room and leave its passage usable.
    const auto &level=Ruins::level(Spring);
    auto &p=*level.find(Exit,1);
    Journey j;
    Combat c;
    Motion m;
    j.flags=Limit-1;
    j.enter(c,m,Spring,p.x-100,p.y,true);
    assert(scene.stream.prime(Spring));
    scene.stream.budget=0;
    for(int t=0;t<90&&!j.leaving;++t) j.step(c,m,outward(p),Cut::None,false);
    assert(j.leaving);
    while(!j.arrivalDue()) j.step(c,m,{},Cut::None,false);
    assert(!scene.admit(j) && !j.leaving && m.site==Spring && scene.stream.showing(Spring,false));
    assert(j.crossing==Crossing::fadeIn);
    std::sort(times.begin(),times.end());
    printf("%d frames %d late p50 %.2f p95 %.2f ms peak panoramas %d bytes\n",
           frames,late,times[frames/2],times[frames*95/100],peak);
    scene.stream.join();SDL_Quit();
}
