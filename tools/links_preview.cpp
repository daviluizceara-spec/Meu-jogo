// Raw BGRA, 1920x1080 at 60 Hz. Fixed-step replay, no interaction button.
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <cstdio>
static Room scene;
static unsigned frame[width*height];
int main(){
    using namespace Ruins;
    assert(!SDL_Init(0)&&world().load(nullptr)&&scene.init("assets/motion.bin"));
    for(int id:{1,2}){
        Motion m; Journey j; Combat c;
        auto p=level(Spring).find(Exit,id);
        j.enter(c,m,Spring,id==1?3190:p->x,id==1?p->y:p->y-230,true);
        if(id==2)m.grounded=false;
        for(int tick=0;tick<264;tick++){
            Input in{};
            if(id==1 && tick>=22 && tick<184)in.axis=1;
            if(j.crossing&&j.leaving&&j.fade==Crossing::fadeOut)
                while(!scene.gallery.ready(j.destination))SDL_Delay(1);
            j.step(c,m,in,Cut::None,false);
            if(tick%2==0){
                scene.explore(frame,m,c,j);
                assert(fwrite(frame,1,sizeof frame,stdout)==sizeof frame);
            }
        }
        assert(m.site==p->target);
    }
    scene.gallery.join();
    SDL_Quit();
}
