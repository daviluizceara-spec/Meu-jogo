// Render representative sections of the actual campaign with the game compositor.
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../fauna_range.h"
#include "../menus.h"
#include <cassert>
#include <chrono>

static Room scene;
static unsigned pixels[width*height];
using Clock=std::chrono::steady_clock;

static void capture(const char *dir,const char *label) {
    const std::string path=std::string(dir)+"/"+label+".ppm";
    FILE *file=fopen(path.c_str(),"wb");
    assert(file);
    fprintf(file,"P6\n%d %d\n255\n",width/2,height/2);
    for (int y=0;y<height;y+=2) {
        uint8_t row[width/2*3];
        for (int x=0;x<width;x+=2) {
            const auto color=pixels[y*width+x];
            row[x/2*3]=color>>16; row[x/2*3+1]=color>>8; row[x/2*3+2]=color;
        }
        assert(fwrite(row,sizeof row,1,file)==1);
    }
    assert(!fclose(file));
}

static double elapsed(Clock::time_point start) {
    return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
}

int main(int argc,char **argv) {
    assert(argc==2 && SDL_Init(0)==0 && Ruins::world().load(nullptr));
    assert(scene.init("assets/motion.bin") && Interface::kit().load());
    const int points[][2]={{766,1456},{1300,1664},{2180,1184},{4400,3968},{2360,2080},
        {836,2496},{2200,2128},{3200,2784},{2928,1152},{660,1184}};
    const char *labels[]={"01-Nascente","02-Atrio","03-Ponte","04-Abismo","05-Arquivo",
        "06-Canal","07-Jardim","08-Coro","09-Vigilia","10-Santuario"};
    size_t maxBundle=0;
    for (int site=0;site<Ruins::Count;++site) {
        auto begin=Clock::now();
        assert(scene.stream.prime(site,false));
        const double loading=elapsed(begin);
        maxBundle=std::max(maxBundle,scene.stream.resident.bytes(scene.npcs));
        Motion m; Combat c; Journey j;
        j.enter(c,m,site,points[site][0],points[site][1],true);
        j.fade=0;
        m.time=1.20f;
        j.heroAnimation.advance(m,c,{},false);
        scene.explore(pixels,m,c,j);
        capture(argv[1],labels[site]);
        std::vector<double> times;
        for(int frame=0;frame<36;++frame){
            m.time+=1.f/60;
            begin=Clock::now();
            scene.explore(pixels,m,c,j);
            if(frame>=6) times.push_back(elapsed(begin));
        }
        std::sort(times.begin(),times.end());
        printf("%s load %.2f p50 %.2f p95 %.2f ms\n",labels[site],loading,times[15],times[28]);
    }

    Motion m; Combat c; Journey j;
    j.enter(c,m,Ruins::Shrine,0,0,true,true);
    j.fade=0;
    assert(scene.stream.prime(Ruins::Shrine,true));
    auto &boss=c.boss;
    boss.waiting=false;
    boss.hp=26;
    for(int phase=0;phase<2;++phase) {
        boss.second=phase;
        boss.count=0;
        boss.plan(m);
        boss.enter(Guardian::Strike);
        boss.age=4;
        m.x=boss.x-295;
        m.y=boss.y;
        c.action.kind=Cut::Across;
        c.action.tick=c.action.timing().first+1;
        j.heroAnimation.advance(m,c,{},false);
        scene.explore(pixels,m,c,j);
        capture(argv[1],phase?"combate-guardiao-fase2":"combate-guardiao-fase1");
    }

    Fauna::Pack pack;
    Fauna::Trial trial;
    assert(pack.load());
    trial.reset();
    for (int n=0;n<170;++n) trial.step({},Cut::None);
    for(int k=0;k<3;++k) {
        auto &enemy=trial.field.enemies[k];
        trial.motion.followMap(true,trial.combat.lab.movement);
        trial.motion.cam=limit(enemy.x-1440,0,trial.motion.mapW-2880);
        trial.draw(scene,pixels,pack,false);
        capture(argv[1],k==0?"combate-casco":k==1?"combate-saltador":"combate-esporideo");
    }

    j.enter(c,m,Ruins::Spring,Tale::anchors[0].x+150,Tale::anchors[0].y,true);
    j.fade=0;
    assert(scene.stream.prime(Ruins::Spring,false));
    j.book.start(0,j.journal,Ruins::Spring,j.flags);
    j.book.age=30;
    assert(j.book.npc==0);
    scene.explore(pixels,m,c,j);
    capture(argv[1],"ui-dialogo");
    j.book.close();

    Preferences settings;
    Menus menu(true,true,true);
    const Menus::Page pages[]={Menus::Home,Menus::Pause,Menus::Map,Menus::Relics,Menus::Skills,Menus::Diary,Menus::SettingsPage};
    const char *screens[]={"ui-titulo","ui-pausa","ui-mapa","ui-inventario","ui-habilidades","ui-diario","ui-opcoes"};
    for(unsigned i=0;i<sizeof pages/sizeof *pages;++i){
        menu.open(pages[i]);
        menu.enterVisuals(true);
        scene.explore(pixels,m,c,j);
        if(pages[i]==Menus::Home) Interface::kit().paintBackground(pixels,0);
        menu.draw(pixels,j,m,scene.npcs,settings,false,&scene.gallery);
        capture(argv[1],screens[i]);
    }
    int transfers=0;
    double coldest=0;
    for (int site=0;site<Ruins::Count;++site) {
        const auto &level=Ruins::level(site);
        for (int k=0;k<level.n;++k) {
            const auto &exit=level.points[k];
            if (exit.kind!=Ruins::Exit || exit.target<0) continue;
            assert(Ruins::world().contains(exit.target) && exit.partner>=0);
            j.enter(c,m,site,exit.x,exit.y,true);
            assert(scene.stream.prime(site,false));
            j.travel(exit.target,exit.spawn,exit.elevation);
            j.direction=exit.side;
            j.crossing=Crossing::fadeIn;
            j.fade=Crossing::fadeOut;
            const auto begin=Clock::now();
            while (!scene.admit(j)) {
                assert(m.site==site && scene.stream.showing(site,false) && j.leaving);
                SDL_Delay(1);
            }
            coldest=std::max(coldest,elapsed(begin));
            j.step(c,m,{},Cut::None,false);
            assert(m.site==exit.target && scene.stream.showing(m.site,false));
            ++transfers;
        }
    }
    printf("%d configured directed room passages streamed and committed | slowest %.2f ms\n",transfers,coldest);
    printf("Lua shared %zu bytes | largest regional bundle %zu bytes\n",scene.lua.bytes(),maxBundle);
}
