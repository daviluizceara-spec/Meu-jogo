#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "../controls.h"
#include "ruins_route.h"
#include <chrono>
#include <cassert>
#include <cstdio>
using namespace Tale;
static Room scene;
static unsigned pixels[width*height];
static Journey j;
static Combat c;
static Motion m;
static void snapshot(int id,const char *key){
    scene.explore(pixels,m,c,j);
    char path[120];
    snprintf(path,sizeof path,"%s-%d.bgra",key,id);
    auto f=fopen(path,"wb");assert(f);
    assert(fwrite(pixels,4,width*height,f)==width*height);fclose(f);
}
static void at(int index,int offset=0){
    auto a=anchors[index];
    j.enter(c,m,a.site,a.x+offset,a.y,true);
    assert(m.grounded && level(a.site).supports(a.x+offset,a.y));
    j.fade=0;
}
static void visit(int index){
    at(index);
    if(j.encounter(c,m)!=index) fprintf(stderr,"Unavailable %d at %d,%d\n",index,int(m.x),int(m.y));
    assert(j.encounter(c,m)==index);
    assert(j.interact(c,m,{},true,2));
}
static void command(bool confirm=false,bool back=false,bool down=false){
    assert(j.interact(c,m,{confirm,back,false,down},false,2));
}
static void choose(int option=0){
    auto &b=j.book;
    while(!b.last()) command(true);
    for(int k=0;k<option;k++) command(false,false,true);
    command(true);
}
static void check(const char *key){assert(j.book.open() && !strcmp(j.book.line().key,key));}
static void testController(){
#if SDL_VERSION_ATLEAST(2,0,14)
    assert(!SDL_Init(SDL_INIT_GAMECONTROLLER|SDL_INIT_VIDEO));
    Controls k;
    int id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX,0);
    assert(id>=0);
    auto v=SDL_JoystickOpen(id); assert(v);
    bool show=false,done=false;
    auto poll=[&](){
        k.modal=j.book.open();
        auto in=k.poll(show,done,&c.lab);
        if(k.modal) assert(!in.jump && !in.tap && !in.hurt && !k.use && k.request==Cut::None);
        j.interact(c,m,k.talk,k.use,2);
        assert(!done);
    };
    auto press=[&](SDL_GameControllerButton button){
        SDL_JoystickSetVirtualButton(v,button,1);poll();poll();
        SDL_JoystickSetVirtualButton(v,button,0);poll();
    };
    at(0,-144);poll();assert(k.pad);
    press(SDL_CONTROLLER_BUTTON_DPAD_UP);check("first");
    press(SDL_CONTROLLER_BUTTON_A);assert(j.book.last());check("first");
    press(SDL_CONTROLLER_BUTTON_DPAD_DOWN);assert(j.book.cursor==1);
    press(SDL_CONTROLLER_BUTTON_A);check("question");
    press(SDL_CONTROLLER_BUTTON_Y);assert(j.book.record==0 && !c.lab.open);
    press(SDL_CONTROLLER_BUTTON_DPAD_UP);assert(j.book.record==3);
    press(SDL_CONTROLLER_BUTTON_B);assert(j.book.record<0);
    press(SDL_CONTROLLER_BUTTON_B);assert(!j.book.open());
    SDL_JoystickSetVirtualAxis(v,SDL_CONTROLLER_AXIS_TRIGGERRIGHT,32767);poll();
    assert(j.book.record==0);
    SDL_JoystickClose(v);
    assert(!SDL_JoystickDetachVirtual(id));poll();
    assert(!j.book.open());
    puts("SDL virtual controller: conversation, hold, choice, journal, cancel, disconnect OK");
#endif
}
int main(){
    assert(world().load(nullptr));
    auto start=std::chrono::steady_clock::now();
    assert(scene.init("assets/motion.bin") && scene.spring.prepare(level(Spring)));
    printf("Scene init %.1f ms\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
    const char *dir="saves";
    remove("saves/ruinas-0.sav");remove("saves/ruinas-1.sav");
    Journal old;
    assert(old.open(dir));
    Journal::Record prior;
    prior.format=0x13555254;prior.rest=Bell;prior.flags=Ferry|Gate;prior.revision=1;prior.check=prior.sum();
    assert(old.transfer(prior,1,true));
    j.begin(c,m,dir);
    assert(!j.journal.current.story() && j.flags==(Ferry|Gate) && j.checkpoint==Bell);
    testController();
    at(3,316);assert(j.near(m) && j.near(m)->kind==Dock && j.encounter(c,m)<0);
    at(6);assert(j.encounter(c,m)==6);
    c.foe.phase=Vespera::Dive;c.foe.x=m.x;c.foe.y=m.y-200;
    assert(j.encounter(c,m)<0);
    puts("Priority: dock, nearby threat OK");
    for(int id=0;id<Count;id++){
        SurfaceGraph graph;
        graph.build(level(id));
        for(auto a:anchors) if(a.site==id) assert(graph.find(a.x,a.y)>=0);
    }
    int pages=0,combinations=0;
    for(int state:{0,int(Limit)-1}){
        j.flags=state;
        for(int k=0;k<13;k++){
            at(k);
            assert(j.encounter(c,m)==k);
        }
    }
    j.flags=j.journal.current.region();
    puts("All anchors with no unlocks and with all regional unlocks OK");
    for(int i=0;i<4;i++){
        auto &p=people[i];auto &book=j.book;
        at(i,i==0?-144:144);
        assert(j.encounter(c,m)==i);
        auto &art=scene.npcs;
        art.select(-1);
        auto begin=std::chrono::steady_clock::now();
        assert(art.select(m.site));
        double t=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
        int bytes=art.banks[4].size+art.banks[i].size;
        for(int k=0;k<4;k++){
            assert(bool(art.banks[k].data)==(i==k));
            bytes+=art.banks[k].packed;
        }
        snapshot(i,"world");
        auto profile=[&](){
            auto start=std::chrono::steady_clock::now();
            for(int k=0;k<60;k++){book.tick(2);scene.explore(pixels,m,c,j);}
            return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/60;
        };
        double idle=profile();
        assert(j.interact(c,m,{},true,2));
        check("first");
        command(true);
        snapshot(i,"meet");
        printf("Bank load %.2f ms, art %d bytes, CPU draw world %.2f ms, conversation %.2f ms\n",t,bytes,idle,profile());
        assert(j.interact(c,m,{false,false,false,false,false,true},false,2));
        assert(!book.open());
        visit(i);choose(1);check("question");choose(1);check("defer");choose();
        assert(!book.open() && !(j.journal.current.story()&p.accepted));
        visit(i);choose();choose();check("accept");command(false,true);
        assert(!(j.journal.current.story()&p.accepted));
        visit(i);at((i+1)%4);assert(!book.open());
        for(int o=4;o<13;o++) if(anchors[o].person==i && i%2==0) visit(o);
        visit(i);choose();choose();choose();assert(j.journal.current.story()&p.accepted);
        if(i%2){
            visit(i);check("active");choose();
            for(int o=4;o<13;o++) if(anchors[o].person==i) visit(o);
        }
        Journal before;assert(before.open(dir));
        assert(before.current.story()==j.journal.current.story());
        visit(i);check("ready");command(false,true);
        assert(!(j.journal.current.story()&p.completed));
        visit(i);check("ready");
        j.journal.available=false;choose();
        assert(book.open() && book.failure && !(j.journal.current.story()&p.completed));
        j.journal.available=true;choose();
        auto rev=j.journal.current.revision;
        assert(!book.open() && j.journal.current.story()&p.completed);
        Journal saved;assert(saved.open(dir));
        assert(saved.current.story()==j.journal.current.story() && saved.current.region()==(Ferry|Gate));
        visit(i);check("done");choose();
        assert(j.journal.current.revision==rev);
        assert(j.interact(c,m,{false,false,false,false,true},false,2));
        book.record=i;snapshot(i,"reward");command(false,true);
        for(int late:{0,int(Victory)}){
            unsigned goals=0;
            for(int o=0;o<p.count;o++) goals|=p.goals[o].bit;
            for(int k=0;k<(4<<p.count);k++){
                unsigned bits=(k&1?p.accepted:0u)|(k&2?p.completed:0u);
                for(int o=0;o<p.count;o++) if(k&(4<<o)) bits|=p.goals[o].bit;
                combinations++;
                const char *expected=bits&p.completed?(late?"post":"done"):!(bits&p.accepted)?
                    (late?"first_late":"first"):(bits&goals)==goals?"ready":late?"active_late":"active";
                assert(!strcmp(p.nodes[entry(p,bits,late)].key,expected));
            }
        }
        for(int n=0;n<11;n++){
            book.npc=i;book.visit(n);
            auto &node=p.nodes[n];
            for(int l=0;l<node.pages;l++){
                book.page=l;pages++;
                assert(Interface::Canvas{pixels}.wrap(Interface::Body,370,200,1380,node.line[l])<=2);
                for(int k=0;k<node.count;k++) assert(Interface::kit().font[Interface::Label].measure(node.choices[k].text)<1050);
                scene.explore(pixels,m,c,j);
            }
        }
        book.close();
        printf("%s: branches, cancellation, retry, idempotence and reload OK, bank %d bytes\n",p.name,scene.npcs.banks[i].size);
    }
    assert(combinations==176);puts("176 runtime rule combinations OK");
    assert(pages==75 && j.journal.current.story()==131071);
    assert(j.journal.commit(Vigil,j.flags|Victory));
    j.begin(c,m,dir);
    assert(j.flags&Victory && j.journal.current.story()==131071);
    for(int i=0;i<4;i++) {visit(i);check("post");choose();}

    printf("44 nodes, %d pages; 13 anchors; legacy save, all 17 bits, victory OK\n",pages);
}
