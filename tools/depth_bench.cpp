// Fixed camera sweep for the five families plus both expanded companion rooms.
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <chrono>
#include <cstdio>

static unsigned image[width*height];
static Room scene;
using Clock=std::chrono::steady_clock;
static double ms(Clock::time_point start){
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}
static void capture(const char *dir,int site){
    char path[512];
    snprintf(path,sizeof path,"%s/%d.bgra",dir,site);
    FILE *f=fopen(path,"wb");
    assert(f && fwrite(image,sizeof image,1,f)==1 && !fclose(f));
}
int main(int argc,char **argv){
    using namespace Ruins;
    assert(world().load(nullptr)&&scene.init("assets/motion.bin"));
    if(const char *v=getenv("TRAV_LIGHT_QUALITY")){
        scene.lighting.cfg.quality=atoi(v);
        assert(scene.lighting.cfg.quality==1||scene.lighting.cfg.quality==2);
        if(scene.lighting.cfg.quality==1)scene.useReducedGraphics();
    }
#ifdef TRAV_TRACY
    for(int i=0;i<400 && !TracyIsConnected;++i) SDL_Delay(25);
#endif
    const int points[][3]={{Spring,1920,2784},{Canal,6240,3200},{Steps,2820,3280},
                          {Garden,1705,1920},{Choir,2200,2784},{Vigil,2928,1152},{Shrine,1760,1184}};
    for(auto &p:points){
        const auto &l=level(p[0]);
        assert(l.supports(p[1],p[2]));
        Motion m; Combat c; Journey j;
        j.enter(c,m,p[0],p[1],p[2],true);
        m.time=1.25f;
        int x=m.cam,y=m.camY;
        auto start=Clock::now();
        assert(scene.stream.prime(m.site,m.sanctum));
        scene.explore(image,m,c,j);
        double first=ms(start);
        if(argc>1)capture(argv[1],m.site);
        std::vector<double> times;
        unsigned late=0;
        for(int f=0;f<126;++f){
            m.time=1.25f+f/60.f;
            m.cam=limit(x+84*sinf(f*.038f),0,l.w-Motion::viewW);
            m.camY=limit(y+51*sinf(f*.044f),0,l.h-Motion::viewH);
            start=Clock::now();
            scene.explore(image,m,c,j);
            auto t=ms(start);
            TRAV_FRAME();
            if(f<6)continue;
            times.push_back(t);
            late+=t>1000./60;
        }
        std::sort(times.begin(),times.end());
        printf("%s first %.2f ms p50 %.2f ms p95 %.2f ms max %.2f ms over %u/120\n",
               l.name,first,times[60],times[113],times.back(),late);
    }
}
