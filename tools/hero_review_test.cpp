#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../hero_review.h"
#include <cassert>

using namespace HeroAnimation;
static Room scene;
static unsigned frame[width*height], preview[width*height/4];

int main(int argc,char**){
    assert(!SDL_Init(0) && Ruins::world().load(nullptr) && scene.init("assets/motion.bin"));
    assert(Interface::kit().load());
    Review review;
    bool film=argc>1;
    for(int i=0;i<Review::count;++i){
        assert(review.item==i);
        bool seen[StateCount]{};
        for(int t=0;t<demos[i].ticks;++t){
            review.step();
            seen[review.animation.state]=true;
            for(float q:review.animation.pose.p)assert(std::isfinite(q));
            if(film && !(t%4)){
                review.draw(scene,frame,false);
                for(int y=0;y<height;y+=2)
                    for(int x=0;x<width;x+=2)preview[y*width/4+x/2]=frame[y*width+x];
                assert(fwrite(preview,sizeof preview,1,stdout)==1);
            }
        }
        fprintf(stderr,"%s: %d ticks%s\n",demos[i].name,demos[i].ticks,
                seen[demos[i].expected]?"":", missing expected state");
        assert(seen[demos[i].expected]);
        if(demos[i].expected==Heal)assert(seen[HealEnd] && review.animation.serial[Mend]==1);
        if(demos[i].expected==Interact)assert(review.animation.serial[Touch]==1);
        if(demos[i].expected==Dodge)
            assert(!review.motion.burst && !review.motion.immunity && review.combat.life.hp==review.combat.life.maximum);
        review.select(1);
    }
    assert(review.item==0);
    SDL_Quit();
}
