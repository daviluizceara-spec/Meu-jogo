// Render-only camera travel at 1920x1080 after room load. No presentation or simulation.
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <chrono>
#include <cstdio>
static Room scene;
static unsigned pixels[width*height];
int main(){
    using Clock=std::chrono::steady_clock;
    auto boot=Clock::now();
    assert(Ruins::world().load(nullptr)&&scene.init("assets/motion.bin"));
    printf("map and shared assets %.2f ms\n",std::chrono::duration<double,std::milli>(Clock::now()-boot).count());
    const int focus[][2]={{288,1456},{1504,1280},{2336,1184},{2032,1728},{1576,2080},
                           {2648,1152},{2320,2128},{2544,2608},{1616,928},{1760,1184}};
    for(int s=0;s<Ruins::Count;s++){
        Motion m; Journey j; Combat c;
        j.enter(c,m,s,focus[s][0],focus[s][1],true);
        auto &l=Ruins::level(s);
        int ox=m.cam,oy=m.camY;
        auto load=Clock::now();
        assert(scene.stream.prime(s));
        double ready=std::chrono::duration<double,std::milli>(Clock::now()-load).count();
        double times[180];
        int late=0;
        for(int n=-6;n<180;n++){
            m.time=1.125f+n/60.f;
            m.cam=std::max(0,std::min(l.w-2880,ox+int(390*sinf(n*.022f))));
            m.camY=std::max(0,std::min(l.h-1620,oy+int(183*sinf(n*.031f))));
            auto t=Clock::now();
            scene.explore(pixels,m,c,j);
            if(n<0)continue;
            times[n]=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
            late+=times[n]>1000./60;
        }
        std::sort(times,times+180);
        printf("%c %s median %.2f ms p95 %.2f ms max %.2f ms late %d/180 synchronous selection %.2f ms\n",
            'A'+s,l.name,times[90],times[170],times[179],late,ready);
    }
}
