#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <cstdio>
#include <chrono>

using namespace Ruins;
static Room scene;
static unsigned pixels[width*height];
static void capture(const char *name,Journey &j,Combat &c,Motion &m,bool output){
    scene.explore(pixels,m,c,j);
    if(!output)return;
    char path[100];snprintf(path,sizeof path,"%s.ppm",name);
    auto f=fopen(path,"wb");assert(f);
    fprintf(f,"P6\n960 540\n255\n");
    unsigned char row[960*3];
    for(int y=0;y<height;y+=2){
        for(int x=0;x<width;x+=2){
            unsigned p=pixels[y*width+x];
            row[x/2*3]=p>>16;row[x/2*3+1]=p>>8;row[x/2*3+2]=p;
        }
        assert(fwrite(row,sizeof row,1,f)==1);
    }
    fclose(f);
}
static void tick(Journey &j,Combat &c,Motion &m,int steps,Cut cut=Cut::None,Input in={}){
    for(int i=0;i<steps;i++)j.step(c,m,in,i==0?cut:Cut::None,false);
    assert(c.life.alive());
}
int main(int argc,char **){
    const bool output=argc>1;
    assert(!SDL_Init(0)&&world().load(nullptr)&&scene.init("assets/motion.bin"));
    static Journey j;
    Combat c; Motion m;
    assert(j.journal.open("build/test-save"));
    int present=0;
    for(int site=0;site<Count;site++){
        auto &l=level(site);
        auto in=l.find(Seat);if(!in)in=l.find(Arrival);
        j.enter(c,m,site,in?in->x:128,in?in->y:1664,true);
        present+=j.interactives.count-(j.interactives.gate>=0);
        printf("%s: %d authored placements\n",l.name,j.interactives.count);
    }
    assert(present==int(sizeof Interactive::placements/sizeof *Interactive::placements));
    j.enter(c,m,Spring,441,1456,true);
    int energy=c.life.energy;
    auto &props=j.interactives;
    auto &urn=props.props[0];
    assert(urn.type==0&&urn.hp==2);
    capture("nascente-intacto",j,c,m,output);
    tick(j,c,m,38,Cut::Across);
    assert(urn.hp==1&&!urn.broken);
    capture("nascente-danificado",j,c,m,output);
    tick(j,c,m,23,Cut::Across);
    assert(urn.broken&&props.shardCount>=4&&c.life.energy==energy);
    capture("nascente-ruptura",j,c,m,output);
    tick(j,c,m,80);
    m.x=656;m.face=1;
    tick(j,c,m,19,Cut::None,{1});
    assert(fabsf(props.props[1].bend)>.38f);
    capture("grama-dobrada",j,c,m,output);
    m.x=656;m.vx=0;m.face=1;
    tick(j,c,m,22,Cut::Across);
    assert(props.props[1].broken);
    capture("grama-cortada",j,c,m,output);
    j.enter(c,m,Spring,441,1456,true);
    assert(props.props[0].hp==2&&!props.props[1].broken&&!props.shardCount);
    puts("Impact once per swing; break emits painted fragments; bend, cut, reentry and no Lume OK");
    for(int site:{Archive,Garden}){
        auto d=level(site).find(Exit,Interactive::concealedDoor);
        int sign=d->side==Right?1:-1;
        j.flags=0;
        j.enter(c,m,site,d->x-sign*222,d->y,true);
        c.foe.phase=Vespera::Gone;c.foe.hp=0;
        if(c.pair){c.nacar.phase=Nacar::Gone;c.nacar.hp=0;}
        assert(props.closed()&&m.terrain.count==level(site).count+1);
        tick(j,c,m,43,Cut::None,{float(sign)});
        assert(!j.leaving&&m.site==site&&props.closed());
        capture(site==Archive?"parede-arquivo":"parede-jardim",j,c,m,output);
        auto &wall=props.props[props.gate];
        for(int hit=0;hit<2;hit++){
            tick(j,c,m,41,Cut::Across);
            assert(wall.hp==2-hit&&props.closed());
        }
        tick(j,c,m,1,Cut::Across);
        for(int t=0;t<18&&!wall.pending;t++)tick(j,c,m,1);
        assert(wall.pending&&props.closed()&&!(j.flags&Discovered));
        tick(j,c,m,wall.pending);
        assert(!props.closed()&&(j.flags&Discovered)&&m.terrain.count==level(site).count);
        assert(j.journal.current.region()&Discovered);
        capture(site==Archive?"arquivo-ruptura":"jardim-ruptura",j,c,m,output);
        for(int t=0;t<150&&m.site==site;t++)tick(j,c,m,1,Cut::None,{float(sign)});
        assert(m.site==d->target&&!props.closed());
        printf("Link %d side %d: solid until commit, save and passage preserved\n",d->id,site);
    }
    Journal old;
    assert(old.open("build/test-save") && (old.current.region()&Discovered));
    j.flags=old.current.region();
    j.enter(c,m,Garden,450,1664,true);
    assert(!props.closed());
    puts("20-byte save reopened; existing discovery opens both sides");
    scene.gallery.join();
    SDL_Quit();
}
