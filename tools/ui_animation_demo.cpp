// Scripted SDL capture of the UI at 60 fps. No gameplay values are changed by the UI.
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../menus.h"
#include <cassert>
#include <cstdio>
static Room scene;
static Journey j;
static Combat c;
static Motion m;
static unsigned frame[width*height],small[width*height/4];
static constexpr double ms=1000.0/60.0;

static void output(){
    for(int y=0;y<height;y+=2)
        for(int x=0;x<width;x+=2)small[y*width/4+x/2]=frame[y*width+x];
    assert(fwrite(small,sizeof small,1,stdout)==1);
}
int main(){
    using namespace Ruins;
    assert(!SDL_Init(0)&&world().load(nullptr)&&scene.init("assets/motion.bin"));
    Preferences prefs;
    Menus nav(true,true);nav.enterVisuals(false);
    for(int f=0;f<110;f++){
        int before=nav.row;
        if(f==29||f==49||f==69)nav.row++;
        if(before!=nav.row)nav.retargetVisuals(nav.page,before,false);
        Interface::kit().paintTitle(frame);
        nav.draw(frame,j,m,scene.npcs,prefs,true);
        output();nav.advanceVisuals(ms,false);
    }
    j.enter(c,m,Spring,675,1456,true);
    c.life.energy=4;
    for(int f=0;f<185;f++){
        m.time+=ms*.001f;
        if(f==28||f==38||f==55||f==73){c.life.wound=0;c.life.hit();}
        if(f==132){++c.life.hp;c.life.energy-=c.life.cost;c.life.bloom=48;}
        c.life.tick();
        scene.explore(frame,m,c,j,ms);
        output();
    }
    j.enter(c,m,Shrine,928,1184,true,true);
    for(int f=0;f<225;f++){
        auto &b=c.boss;
        m.time+=ms*.001f;
        b.age=268+f*2;
        if(f==52){b.hp=13;b.state=Guardian::Stalk;b.age=0;}
        if(f==69)b.hp=10;
        if(f==93){b.hp=8;b.second=true;b.state=Guardian::Fracture;}
        if(b.state==Guardian::Fracture)b.age=105+(f-93)*2;
        if(f==124){b.hp=5;b.state=Guardian::Stalk;}
        if(f>=145){b.hp=0;b.state=Guardian::Fall;b.age=(f-145)*3;}
        scene.explore(frame,m,c,j,ms);
        output();
    }
    scene.gallery.join();
    SDL_Quit();
}
