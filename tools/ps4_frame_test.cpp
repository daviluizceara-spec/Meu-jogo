#define SDL_MAIN_HANDLED
#include "../console_frame.h"
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <chrono>
#include <cstdio>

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
        for(int mode: {0,1,1,0}){
            scene.reducedGraphics=scene.gallery.reducedGraphics=false;
            scene.lighting.cfg.quality=fullQuality;
            scene.vfx.cfg.quality=1; // Match console VFX before and after.
            scene.vfx.site=-2;
            if(mode)scene.useReducedGraphics();
            double timings[90];
            for(int i=-8;i<90;i++){
                m.time=1+i/60.f;
                auto start=Clock::now();
                scene.explore(frame,m,c,j);
                if(i>=0)timings[i]=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            }
            std::sort(timings,timings+90);
            printf("%s %s median %.2f ms p95 %.2f ms\n",level.name,mode?"PS4":"base",timings[45],timings[85]);
        }
    }
    scene.gallery.join();
    SDL_Quit();
}
