#define SDL_MAIN_HANDLED
#include "../console_frame.h"
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdint>

static Room scene;
static unsigned frame[width*height];
using Clock=std::chrono::steady_clock;

static void compareTransfer(){
    // Odd width and a padded destination exercise both the SIMD tail and pitch.
    constexpr int w=17,h=5,pitch=80;
    alignas(16) unsigned result[h*pitch/4]={};
    auto dst=SDL_CreateRGBSurfaceWithFormatFrom(result,w,h,32,pitch,SDL_PIXELFORMAT_BGR888);
    auto ref=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_BGR888);
    auto src=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
    assert(dst&&ref&&src);
    assert(!SDL_SetSurfaceBlendMode(src,SDL_BLENDMODE_NONE));
    auto p=static_cast<unsigned*>(src->pixels);
    for(int i=0;i<w*h;i++)p[i]=0xff000000|(i*0x217349&0xffffff);
    assert(!SDL_BlitSurface(src,nullptr,ref,nullptr));
    assert(copyConsoleFrame(*dst,p,w,h));
    for(int y=0;y<h;y++){
        auto row=static_cast<unsigned*>(ref->pixels)+y*ref->pitch/4;
        for(int x=0;x<w;x++)assert((row[x]&0xffffff)==result[y*pitch/4+x]);
        for(int x=w;x<pitch/4;x++)assert(!result[y*pitch/4+x]);
    }
    assert(!copyConsoleFrame(*ref,p,w-1,h));
#ifndef TRAV_BASE143
    alignas(16) unsigned direct[h*pitch/4]{};
    writeConsoleFrame(direct,pitch,p,w,h,true);
    assert(!memcmp(result,direct,sizeof result));
    // Tinting, partial coverage, transparent rows and a non-multiple-of-four tail.
    unsigned data[259], old[259], actual[259];
    unsigned seed = 25;
    for (unsigned tint : {0xffffffu,0x1c83dau,0u}) {
        for (int i=0;i<259;++i) {
            seed = seed*1664525u+1013904223u;
            data[i] = i%5==0 ? 0 : i%5==1 ? (seed | 0xff000000) : seed;
            old[i] = actual[i] = seed^0x17183ab5;
        }
        Nascente::overRow(actual,data,259,tint);
        for (int i=0;i<259;++i)
            assert(actual[i] == Nascente::over(old[i],Light::tint(data[i],tint)));
    }
#endif
    SDL_FreeSurface(dst);SDL_FreeSurface(ref);SDL_FreeSurface(src);
    puts("PS4 RGB order matches SDL; odd width, padded pitch and size checks OK");
}

int main(){
    assert(!SDL_Init(0));
    compareTransfer();
    using namespace Ruins;
    assert(world().load(nullptr)&&scene.init("assets/motion.bin"));
    int fullQuality=scene.lighting.cfg.quality;
    const int sites[]={Spring,Canal,Choir};
    const int focus[][2]={{288,1456},{1990,2112},{2544,2608}};
    for(int index=0;index<3;index++){
        int site=sites[index];
        Motion m;Journey j;Combat c;
        auto &level=Ruins::level(site);
        j.enter(c,m,site,focus[index][0],focus[index][1],true);
        for(int mode: {0,1}) {
            scene.reducedGraphics=scene.gallery.reducedGraphics=false;
            scene.lighting.cfg.quality=fullQuality;
            scene.vfx.cfg.quality=1;
            scene.vfx.site=-2;
            if(mode)scene.useReducedGraphics();
            double timings[90];
            uint64_t hash = UINT64_C(14695981039346656037);
            for(int i=-8;i<90;i++){
                m.time=1+i/60.f;
                m.cam = fminf(fmaxf(0,m.x-1440+i*3),fmaxf(0,m.mapW-2880));
                auto start=Clock::now();
                scene.explore(frame,m,c,j);
                if(i>=0) {
                    timings[i]=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
                    // Outside the timed scope. Compare the complete 1080p image.
                    for (auto pixel:frame) hash=(hash^pixel)*UINT64_C(1099511628211);
                }
            }
            std::sort(timings,timings+90);
            printf("%s %s median %.3f ms p95 %.3f ms hash %016llx\n",
                   level.name,mode?"PS4":"base",timings[45],timings[85],static_cast<unsigned long long>(hash));
        }
    }
    scene.gallery.join();
    SDL_Quit();
}
