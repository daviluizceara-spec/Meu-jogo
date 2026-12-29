#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../menus.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <new>

static int allocations=0;
void *operator new(size_t size){
    if(auto p=malloc(size?size:1)){++allocations;return p;}
    throw std::bad_alloc();
}
void *operator new[](size_t size){return ::operator new(size);}
void operator delete(void *p) noexcept{free(p);}
void operator delete[](void *p) noexcept{free(p);}
void operator delete(void *p,size_t) noexcept{free(p);}
void operator delete[](void *p,size_t) noexcept{free(p);}

static bool close(float a,float b){return fabsf(a-b)<.0005f;}
static void clockAndRetarget(){
    using namespace UiAnim;
    auto play=[](int fps){
        Track<4> t;
        t.set({0,1,0,40}); // position, scale, opacity, dimension
        t.append({120,1.2f,1,62},140);
        t.append({120,1.2f,1,62},40,Ease::Linear);
        t.append({90,1,.5f,48},150,Ease::InOut);
        auto run=[&](double span){
            while(span>0){
                double step=std::min(span,1000.0/fps);
                t.advance(step);
                span-=step;
                if(span<1e-8)break;
            }
        };
        run(228);
        auto value=t.value;
        t.to({20,1,1,88},140);
        assert(t.value==value);
        run(160);
        assert(!t.active()&&t.value[0]==20&&t.value[3]==88);
        t.to({0,1,0,0},60); t.advance(30);
        float interrupted=t.get();t.cancel();t.advance(100);
        assert(t.get()==interrupted&&!t.active());
        t.set({0,1,1,100});
        assert(!t.active()&&t.value[3]==100);
        return value;
    };
    auto begin=allocations,baseFps=60;
    auto ref=play(baseFps);
    for(int fps:{8,15,24,30,60,120,144}){
        auto y=play(fps);
        for(unsigned channel=0;channel<4;channel++)assert(close(y[channel],ref[channel]));
    }
    Track<3> color;color.set(rgb(0x4dadb5));color.to(rgb(0xbd6351),180);
    color.advance(90);assert(rgb(color.value)!=0x4dadb5&&rgb(color.value)!=0xbd6351);
    color.settle();assert(rgb(color.value)==0xbd6351);
    assert(begin==allocations);
    puts("8/15/24/30/60/120/144 FPS: same values at equal times; sequences, interruption, cancel, RGB and zero allocations OK");
}

static void metersAndMenus(){
    UiAnim::Meter life;
    life.reset(7);
    life.update(6,0,false);life.update(6,45,false);
    float v=life.shown.get();assert(v>6&&v<7&&life.loss.get()==7);
    life.update(4,0,false);assert(life.shown.get()==v&&life.loss.get()==7);
    life.update(4,205,false);assert(life.shown.get()==4&&life.loss.get()>4);
    life.update(5,0,false);assert(life.recovering&&life.shown.get()==4);
    life.update(5,280,false);assert(life.shown.get()==5&&!life.shown.active());
    life.update(1,14,true);assert(life.shown.get()==1&&life.loss.get()==1&&!life.accent.active());

    Menus nav(false,true);
    Preferences prefs;Journal saved;auto sound=new Sound;
    nav.enterVisuals(false);
    for(int k=0;k<100;k++){
        Tale::Command cmd{};cmd.down=true;
        auto before=nav.page;int row=nav.row;
        assert(nav.input(cmd,0,false,false,prefs,saved,*sound)==Menus::Stay);
        nav.retargetVisuals(before,row,false);
        assert(nav.row==(k+1)%7);
        nav.advanceVisuals(5,false);
    }
    Tale::Command press{};press.confirm=true;
    nav.row=0;assert(nav.input(press,0,false,false,prefs,saved,*sound)==Menus::Resume);
    nav.page=Menus::Map;
    nav.input(press,0,false,false,prefs,saved,*sound);
    nav.advanceVisuals(54,false);
    float first=nav.mapMotion.get();assert(first>1&&first<1.32f);
    nav.input(press,0,false,false,prefs,saved,*sound);
    assert(nav.mapMotion.get()==first);
    nav.advanceVisuals(260,false);
    assert(close(nav.mapMotion.get(),1.82f));
    prefs.reduceMotion=true;
    nav.input(press,0,false,false,prefs,saved,*sound);
    assert(nav.mapMotion.get()==1&&!nav.mapMotion.active());
    delete sound;
    puts("Consecutive damage, healing, delayed damage, reduced motion, immediate confirmation and rapid map zoom OK");
}

static void mouseMenus() {
    assert(menuPoint(800,49,1600,1000,1600,1000).x == -1);
    auto middle = menuPoint(800,500,1600,1000,3200,2000);
    assert(middle.x == 960 && middle.y == 540);
    auto edge = menuPoint(1919,1079,1920,1080,1920,1080);
    assert(edge.x == 1919 && edge.y == 1079);
    assert(menuPoint(5,200,600,800,600,800).y == -1);
    Preferences prefs;
    Journal journal;
    auto sound = new Sound;
    Menus home(true,false);
    auto click = [&](Menus &menu, SDL_Point down, SDL_Point up) {
        MenuPointer pointer{};
        pointer.press = pointer.release = true;
        Tale::Command cmd{};
        int dx = 0;
        menu.point(pointer,up,down,up,cmd,dx,prefs,journal,*sound);
        return menu.input(cmd,dx,false,false,prefs,journal,*sound);
    };
    auto center = [](SDL_Rect r) { return SDL_Point{r.x+r.w/2,r.y+r.h/2}; };
    auto row = [&](Menus &menu,int n) { return center(menu.rowBox(n)); };
    assert(click(home,row(home,0),row(home,0)) == Menus::Stay);
    assert(click(home,row(home,2),row(home,1)) == Menus::Stay);
    assert(click(home,row(home,3),row(home,3)) == Menus::Stay && home.page == Menus::SettingsPage);
    assert(click(home,row(home,3),row(home,3)) == Menus::Stay && !prefs.captions);
    auto gain = row(home,1);
    assert(click(home,{Menus::sliderX,gain.y},{Menus::sliderX+Menus::sliderLength/2,gain.y}) == Menus::Stay);
    assert(prefs.gain[1] == 50 && home.edited);
    Menus pause(false,true);
    assert(click(pause,row(pause,1),row(pause,1)) == Menus::Stay && pause.page == Menus::Map);
    MenuPointer drag{};
    drag.press = true;
    Tale::Command cmd{};
    int dx = 0;
    pause.point(drag,{600,500},{600,500},{},cmd,dx,prefs,journal,*sound);
    drag.press = false;
    drag.moved = true;
    pause.point(drag,{690,569},{},{},cmd,dx,prefs,journal,*sound);
    assert(pause.panX == 1 && pause.panY == 1 && pause.zoom == 1);
    drag.moved = false;
    drag.release = true;
    drag.back = true;
    pause.point(drag,{690,569},{},{690,569},cmd,dx,prefs,journal,*sound);
    assert(pause.input(cmd,dx,false,false,prefs,journal,*sound) == Menus::Stay && pause.page == Menus::Pause);
    assert(click(pause,row(pause,2),row(pause,2)) == Menus::Stay && pause.page == Menus::Relics);
    assert(pause.relicCount() == 0);
    pause.page = Menus::Pause;
    journal.current.flags = Ruins::Limit-1;
    journal.current.format |= Abilities::legacy << 10;
    assert(click(pause,row(pause,2),row(pause,2)) == Menus::Stay && pause.page == Menus::Relics);
    assert(click(pause,row(pause,1),row(pause,1)) == Menus::Stay && pause.row == 1);
    delete sound;
    puts("Mouse: disabled saves, same-row activation, volume drag, atlas drag, back, relic selection and letterbox OK");
}

static unsigned frame[width*height];
static void menuDissolve(){
    UiPolish::Dissolve dissolve;
    std::fill_n(frame,width*height,0xff223344u);
    dissolve.begin(frame,false);
    std::fill_n(frame,width*height,0xff8090a0u);
    dissolve.draw(frame);
    assert(frame[200]==0xff223344u);
    dissolve.opacity.advance(75);
    std::fill_n(frame,width*height,0xff8090a0u);
    dissolve.draw(frame);
    assert(frame[200]>0xff223344u&&frame[200]<0xff8090a0u);
    auto address=dissolve.previous.data();
    dissolve.begin(frame,false);
    assert(dissolve.previous.data()==address);
    dissolve.opacity.advance(200);
    assert(!dissolve.active());
    dissolve.begin(frame,true);
    assert(!dissolve.active());
    std::fill_n(frame,width*height,0xff112233u);
    dissolve.draw(frame);
    assert(frame[200]==0xff112233u);
    Hud hud;
    Vitality v;
    hud.update(v,0,true,false);
    v.energy-=2;
    hud.update(v,0,false,false);
    assert(hud.changedLume==v.energy&&!hud.lumeGained&&hud.energy.get()>v.energy);
    hud.update(v,250,false,false);
    assert(hud.energy.get()==v.energy);
    v.energy++;
    hud.update(v,0,false,false);
    assert(hud.lumeGained&&hud.lumeAccent.active());
    hud.update(v,0,false,true);
    assert(!hud.lumeAccent.active()&&hud.energy.get()==v.energy);
    puts("Crossfade endpoints, snapshot reuse, reduced motion and Lume interruption OK");
}
int main(){
    menuDissolve();
    clockAndRetarget();
    metersAndMenus();
    mouseMenus();
    assert(!SDL_Init(0)&&Interface::kit().load());
    Vitality v;Hud hud;
    hud.update(v,0,true,false);
    v.hit();hud.update(v,0,false,false);hud.update(v,120,false,false);
    assert(v.hp==4&&hud.life.shown.get()>4&&hud.life.loss.get()==5);
    hud.draw({frame,0,0,1},v);
    auto src=SDL_CreateRGBSurfaceWithFormatFrom(frame,width,height,32,width*4,SDL_PIXELFORMAT_ARGB8888);
    assert(src);
    for(int dstW:{1280,1920,1600}){
        int dstH=dstW==1600?1000:dstW*9/16;
        auto dst=SDL_CreateRGBSurfaceWithFormat(0,dstW,dstH,32,SDL_PIXELFORMAT_ARGB8888);
        int h=dstW*9/16;
        SDL_Rect fit{0,(dstH-h)/2,dstW,h};
        assert(dst&&!SDL_BlitScaled(src,nullptr,dst,&fit));
        SDL_FreeSurface(dst);
    }
    SDL_FreeSurface(src);
    puts("Rendered HUD and scaled SDL surfaces: 720p, 1080p and 1600x1000 letterboxed OK");
    SDL_Quit();
}
