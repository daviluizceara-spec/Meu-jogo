#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../menus.h"
#include <cassert>
static Room scene;
static unsigned frame[width*height];
static void shot(const char *name){
    char path[160];snprintf(path,sizeof path,"%s.ppm",name);
    auto f=fopen(path,"wb");assert(f);
    fprintf(f,"P6\n960 540\n255\n");
    for(int y=0;y<height;y+=2)for(int x=0;x<width;x+=2){
        unsigned p=frame[y*width+x];unsigned char pixel[]={ (unsigned char)(p>>16),(unsigned char)(p>>8),(unsigned char)p };
        fwrite(pixel,3,1,f);
    }
    fclose(f);
}
int main(){
    using namespace Ruins;
    assert(!SDL_Init(0)&&world().load(nullptr)&&scene.init("assets/motion.bin"));
    static Journey j; Motion m; Combat c; Preferences prefs;
    j.enter(c,m,Spring,2672,1664,true);
    j.checkpoint=Spring;j.flags=Feather|Plume|Wind|Chime;
    j.visits=0b1111111;
    c.life.reset(7);c.life.hp=5;c.life.shownHP=5;c.life.energy=4;c.life.shownEnergy=4;
    Menus menu(true,true);menu.pad=true;
#ifndef TRAV_UI138
    memcpy(frame,Interface::kit().background.data(),sizeof frame);
#else
    Interface::kit().paintTitle(frame);
#endif
    menu.draw(frame,j,m,scene.npcs,prefs,true);
    shot("menu");
    for(auto &e:{std::make_pair(Menus::Pause,"pausa"),std::make_pair(Menus::Map,"mapa"),
                 std::make_pair(Menus::Diary,"diario"),std::make_pair(Menus::SettingsPage,"opcoes")}){
        scene.explore(frame,m,c,j);
        menu.page=e.first;menu.root=Menus::Pause;
        menu.draw(frame,j,m,scene.npcs,prefs,true);
        shot(e.second);
    }
#ifdef TRAV_UI138
    scene.explore(frame,m,c,j);menu.page=Menus::Relics;
    menu.draw(frame,j,m,scene.npcs,prefs,true);
    shot("reliquias");
    Interface::kit().paintTitle(frame);menu.page=Menus::Load;menu.root=Menus::Home;
    j.journal.current.rest=Canal;j.journal.current.revision=5;
    menu.draw(frame,j,m,scene.npcs,prefs,true);
    shot("carregar");
#endif
    scene.explore(frame,m,c,j);
    shot("hud");
    c.life.hp=0;c.life.fallen=100;
    scene.explore(frame,m,c,j);
    shot("morte");
    const auto npcSite=Tale::anchors[0].site;
    auto npc=Tale::anchors[0];
    j.enter(c,m,npcSite,npc.x-140,npc.y,true);
    j.book.npc=npc.person;j.book.node=0;
    scene.explore(frame,m,c,j);
    shot("dialogo");
    j.enter(c,m,Shrine,928,1184,true,true);
    auto &b=c.boss;
    b.state=Guardian::Fracture;b.age=152;b.hp=b.shown=7;b.loss=9;b.second=true;
    scene.explore(frame,m,c,j);
    shot("guardiao");
    scene.gallery.join();
    SDL_Quit();
}
