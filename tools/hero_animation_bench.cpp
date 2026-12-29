#include "../ldtk.h"
#include "../room.h"
#include <chrono>
#include <cstdio>
#include <cassert>
static Room scene;
static unsigned pixels[width * height];
int main() {
    using Clock = std::chrono::steady_clock;
    assert(Ruins::world().load(nullptr) && scene.init("assets/motion.bin"));
    double draws[3][240]{}, ticks[3][480]{};
    for (int run = 0; run < 3; ++run) {
        const auto *start = Ruins::level(Ruins::Spring).find(Ruins::Start);
        Journey j;
        Motion m;
        Combat c;
        j.enter(c,m,Ruins::Spring,start->x,start->y,true);
        for (int i = -48; i < 480; ++i) {
            int f = i < 0 ? 0 : i % 240;
            Input in{f < 32 ? .5f : f < 100 ? 1.f : f > 125 ? -.85f : 0.f,
                     f >= 50 && f < 86, false, f == 108};
            auto a = Clock::now();
            j.step(c,m,in,Cut::None,false);
            auto b = Clock::now();
            if (i >= 0) ticks[run][i] = std::chrono::duration<double,std::micro>(b-a).count();
            if (i % 2) continue;
            scene.explore(pixels,m,c,j);
            if (i >= 0) draws[run][i/2] = std::chrono::duration<double,std::milli>(Clock::now()-b).count();
        }
        std::sort(draws[run],draws[run]+240);
        std::sort(ticks[run],ticks[run]+480);
        printf("Run %d | %dx%d | frame CPU median %.3f ms p95 %.3f ms | physics+visual update median %.3f us p95 %.3f us\n",
               run+1,width,height,draws[run][120],draws[run][227],ticks[run][240],ticks[run][455]);
    }
    scene.gallery.join();
}
