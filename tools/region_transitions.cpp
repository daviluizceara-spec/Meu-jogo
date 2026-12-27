// Exercise real portal fades and SDL decoding with no display or save dependency.
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <cstdio>

static Room scene;
static unsigned pixels[width*height];

int main(){
    using namespace Ruins;
    assert(SDL_Init(0)==0);
    assert(world().load(nullptr) && scene.init("assets/motion.bin"));
    int directions=0;
    for (int i=0;i<Count;i++){
        auto &l=level(i);
        for(int k=0;k<l.n;k++){
            auto &p=l.points[k];
            if(p.kind!=Exit || p.target<0) continue;
            Journey j;
            Motion m;
            Combat c;
            j.flags=Limit-1;
            j.enter(c,m,i,p.x,p.y,true);
            scene.explore(pixels,m,c,j);
            assert(scene.gallery.active==Gallery::skyId(i));
            c.life.hp=3;
            j.step(c,m,{},Cut::None,true);
            assert(j.leaving && j.destination==p.target);
            for(int tick=0;tick<65;tick++){
                if(tick%2==0) scene.explore(pixels,m,c,j);
                j.step(c,m,{},Cut::None,false);
            }
            assert(m.site==p.target && !j.fade && m.grounded && c.life.hp==3);
            assert(m.x==p.spawn && m.y==p.elevation);
            assert(scene.gallery.incoming==-1 && scene.gallery.active==Gallery::skyId(p.target));
            assert(!scene.gallery.art[Gallery::skyId(i)].pixels);
            printf("%02d %c -> %c at %d,%d OK\n",p.id,'A'+i,'A'+p.target,p.spawn,p.elevation);
            directions++;
        }
    }
    assert(directions==29);
    SDL_Quit();
}
