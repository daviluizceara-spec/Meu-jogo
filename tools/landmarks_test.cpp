// Run from the game directory, with an empty directory for a test save and captures.
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../menus.h"
#include "ruins_route.h"
#include <cassert>
#include <chrono>

static Room scene;
static Journey j;
static Combat c;
static Motion m;
static unsigned pixels[width*height];

static void capture(const char *folder,const char *name){
    scene.explore(pixels,m,c,j);
    const auto path=std::string(folder)+"/"+name+".ppm";
    FILE *out=fopen(path.c_str(),"wb");
    assert(out);
    fprintf(out,"P6\n%d %d\n255\n",width,height);
    unsigned char row[width*3];
    for(int y=0;y<height;++y){
        for(int x=0;x<width;++x){
            auto p=pixels[y*width+x];
            row[3*x]=p>>16; row[3*x+1]=p>>8; row[3*x+2]=p;
        }
        assert(fwrite(row,sizeof row,1,out)==1);
    }
    assert(!fclose(out));
}

static void verifyRoutes(int &towerX,int &towerY){
    for(int group=0;group<3;++group){
        int site=Ruins::world().find(Special::keys[group]);
        auto &l=Ruins::level(site);
        SurfaceGraph g;
        g.build(l,0);
        for(const auto &a:Special::anchors) if(a.place==group){
            int here=g.find(a.x,a.y);
            assert(here>=0 && l.supports(a.x,a.y));
            auto path=g.next(here);
            for(int k=0;k<l.n;++k){
                auto &p=l.points[k];
                if(p.kind!=Ruins::Exit) continue;
                int end=g.find(p.x,p.y);
                if(end<0) continue;
                assert(path[end]!=-1 && g.next(end)[here]!=-1);
            }
        }
        if(group==Special::Sino){
            for(const auto &r:g.rows) if(r.y>=1880 && r.y<=1990 && r.left<=3904 && r.right>=3650){
                towerX=std::min(3904,r.right);
                towerY=r.y;
                break;
            }
            if(!towerY) {towerX=4736;towerY=1936;}
        }
        if(group==Special::Colosso){
            int below=g.find(5408,5104), above=g.find(5184,3952);
            assert(below>=0 && above>=0 && g.next(below)[above]!=-1);
        }
    }
    puts("Six interaction points have floor and bidirectional routes to exits using basic movement");
}

static void position(int site,int x,int y){
    j.enter(c,m,site,x,y,false);
    j.toast=0;
    c.foe.hp=0; c.foe.phase=Vespera::Gone;
    c.nacar.hp=0; c.nacar.phase=Nacar::Gone;
    m.grounded=true;
}

static void prompt(Special::Action expected){
    if(j.specialNear(c,m)!=expected)
        fprintf(stderr,"Expected prompt %d, got %d at (%g,%g)\n",expected,j.specialNear(c,m),m.x,m.y);
    assert(j.specialNear(c,m)==expected);
    assert(j.interact(c,m,{},true,0));
}

int main(int argc,char **argv){
    using namespace Special;
    assert(argc==2 && SDL_Init(0)==0 && Ruins::world().load(nullptr));
    int towerX=0,towerY=0;
    verifyRoutes(towerX,towerY);
    assert(scene.init("assets/motion.bin"));
    c.life.reset(5);
    assert(j.journal.open(argv[1]));
    auto &stream=scene.stream;
    auto flags=j.flags=Ruins::Chorus;
    auto save=j.journal.current.revision;
    position(Ruins::Choir,3440,2784);
    const auto begin=std::chrono::steady_clock::now();
    assert(stream.prime(m.site));
    printf("Coro ready in %.1f ms; artwork %zu bytes\n",
           std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count(),
           stream.resident.local->bytes());
    j.journal.available=false;
    prompt(Inscription);
    assert(!j.memory && !j.journal.events.count(seen));
    j.journal.available=true;
    prompt(Inscription);
    assert(j.memory==duration && !j.book.open() && j.journal.current.revision>save);
    save=j.journal.current.revision;
    for(int i=0;i<185;++i) j.step(c,m,{i<14?1.f:0.f,false,false},{},false);
    assert(j.memory==duration-185 && m.x>3440);
    m.followMap(true);
    capture(argv[1],"sino");
    for(int i=0;i<duration-185-390;++i) j.step(c,m,{}, {},false);
    assert(j.message==past);
    position(Ruins::Choir,3440,2784);
    prompt(Inscription);
    assert(j.memory==duration && j.journal.current.revision==save);
    position(Ruins::Choir,towerX,towerY);
    m.camY=850;
    m.cam=std::min(m.cam,2540.f);
    capture(argv[1],"campanario");
    position(Ruins::Choir,4736,1936);
    prompt(Memory);
    assert(j.journal.events.count(items[Sino].id) && j.specialNear(c,m)==None);

    assert(stream.request(Ruins::Steps)==RoomStream::Pending);
    assert(stream.showing(Ruins::Choir,false));
    stream.join();
    assert(stream.activate(Ruins::Steps) && stream.resident.local->first==first[1]);
    position(Ruins::Steps,4848,3952);
    assert(m.terrain.count==Ruins::level(m.site).count+1);
    while(m.x<5166){ assert(m.y==3952 && m.time<3); j.step(c,m,{1,false,false},{},false); }
    assert(j.journal.events.count(chamber));
    capture(argv[1],"colosso");
    prompt(Special::Relic);
    assert(j.journal.events.count(items[Colosso].id));
    position(Ruins::Steps,5352,3952);
    prompt(Winch);
    assert(j.journal.events.count(shortcut) && m.terrain.count==Ruins::level(m.site).count);
    for(int i=0;i<88 && m.y<4080;++i) j.step(c,m,{i<40?1.f:0.f,false,false},{},false);
    assert(m.y>=4080);
    m.x=5536; m.vx=0;
    for(int i=0;i<160 && !m.grounded;++i) j.step(c,m,{}, {},false);
    assert(m.grounded && m.y>4000 && c.life.alive());
    position(Ruins::Steps,5352,3952);
    assert(j.specialNear(c,m)==None && m.terrain.count==Ruins::level(m.site).count);

    position(Ruins::Vigil,5382,1456);
    m.face=1;
    capture(argv[1],"peregrinos");
    position(Ruins::Vigil,5480,1456);
    prompt(Pilgrim);
    Tale::Command confirm{};confirm.confirm=true;
    Tale::Command back{};back.back=true;
    j.interact(c,m,back,false,0);
    assert(!j.journal.events.count(conversation));
    prompt(Pilgrim);
    for(int i=0;i<3;++i) j.interact(c,m,confirm,false,0);
    j.journal.available=false;
    j.interact(c,m,confirm,false,0);
    assert(j.book.failure && j.book.open() && !j.journal.events.count(items[Peregrinos].id));
    j.journal.available=true;
    j.interact(c,m,confirm,false,0);
    assert(!j.book.open() && j.journal.events.count(items[Peregrinos].id));
    position(Ruins::Vigil,5648,1456);
    prompt(Diary);
    assert(j.book.pages==2);
    j.book.close();
    j.flags|=Ruins::Victory;
    prompt(Diary);
    assert(j.book.pages==3);
    j.book.close();
    j.flags=flags;

    Journal load;
    assert(load.open(argv[1]) && load.events==j.journal.events && load.events.count(shortcut));
    Menus nav(false,true);
    nav.listRelics(load);
    assert(nav.relicCount()==3);
    for(int i=0;i<3;++i) assert(nav.relic(i)==&items[i].entry);
    assert(stream.prime(Ruins::Spring) && !stream.resident.local && !scene.gallery.local);
    stream.join();
    SDL_Quit();
    puts("Memory replay, single rewards, failed save retry, hatch descent, diary and persistence OK");
}
