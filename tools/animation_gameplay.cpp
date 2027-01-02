// Recorded through Room::explore and the same world/attack steps as the game.
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "boss_route.h"
#include <cassert>
#include <cstdio>

static Room scene;
static unsigned pixels[width*height], downsampled[width*height/4];
static void capture(const Journey &j,const Motion &m,const Combat &c){
    scene.explore(pixels,m,c,j);
    for(int y=0;y<height;y+=2)
        for(int x=0;x<width;x+=2)downsampled[y*width/4+x/2]=pixels[y*width+x];
    assert(fwrite(downsampled,sizeof downsampled,1,stdout)==1);
}

int main(int argc,char **argv){
    using namespace Ruins;
    assert(argc==2 && world().load(nullptr) && scene.init("assets/motion.bin") && Interface::kit().load());
    Journey j; Motion m; Combat c;
    assert(j.journal.open(argv[1]));
    for(int id=0;id<6;++id){
        int site,x,y;
        if(id<4){
            auto &a=Tale::anchors[id];
            site=a.site;x=a.x+(id==0?-144:144);y=a.y;
        }else{
            auto &v=Economy::vendors[id-4];
            site=v.site;x=v.x;y=v.y;
        }
        j.enter(c,m,site,x,y,true);
        assert(scene.stream.prime(site));
        for(int f=0;f<168;++f){
            if(f==40)assert(j.interact(c,m,{},true,2));
            else if(j.book.open())j.interact(c,m,{},false,1);
            else j.step(c,m,{},Cut::None,false);
            if(!(f%2))capture(j,m,c);
        }
    }
    const auto *p=level(Shrine).find(Throne);
    assert(p);
    j.checkpoint=Shrine;
    j.flags=Clasp;
    j.enter(c,m,Shrine,p->x,p->y,true,true);
    assert(scene.stream.prime(Shrine,true));
    bool phase=false,damaged=false;
    for(int f=0;f<9400 && c.life.alive() && c.boss.alive();++f){
        Cut attack=Cut::None;
        auto input=bossRoute(c,m,attack);
        j.step(c,m,input,attack,false);
        phase|=c.boss.second;
        damaged|=c.boss.state==Guardian::Hurt;
        if(!(f%2) && ((f<520) || (c.boss.second && c.boss.age<100 && f%120<48)))
            capture(j,m,c);
    }
    assert(phase && damaged);
    fprintf(stderr,"6 encounters drawn, boss fought through both phases and hurt under gameplay inputs\n");
}
