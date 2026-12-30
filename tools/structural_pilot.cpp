// Headless route validation. Pass an empty directory for saves and optional captures.
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "ruins_route.h"
#include <cassert>
#include <string>

static SurfaceGraph graphs[Count];
static Room scene;
static unsigned pixels[width * height];
static const char *saveFolder;

static void capture(const Expedition &a,const char *name){
    if(!saveFolder) return;
    scene.explore(pixels,a.m,a.c,a.j);
    std::string path=std::string(saveFolder)+"/"+name+".ppm";
    FILE *out=fopen(path.c_str(),"wb");
    assert(out);
    fprintf(out,"P6\n%d %d\n255\n",width,height);
    unsigned char row[width*3];
    for(int y=0;y<height;++y){
        for(int x=0;x<width;++x){
            unsigned p=pixels[y*width+x];
            row[3*x]=p>>16; row[3*x+1]=p>>8; row[3*x+2]=p;
        }
        assert(fwrite(row,sizeof row,1,out)==1);
    }
    assert(!fclose(out));
}

static void reachability(Site site,std::initializer_list<std::pair<int,int>> optional){
    const auto &l=level(site);
    const auto &graph=graphs[site];
    std::vector<int> places;
    auto support=[&](int x,int y){
        int s=graph.find(x,y);
        assert(s>=0 && l.supports(x,y));
        places.push_back(s);
    };
    for(int p=0;p<l.n;++p)
        if(l.points[p].kind!=Jelly)
            support(l.points[p].x,l.points[p].y);
    for(const auto &a:Tale::anchors)
        if(a.site==site) support(a.x,a.y);
    for(auto p:optional) support(p.first,p.second);
    for(int from:places){
        auto path=graph.next(from);
        for(int to:places)
            if(path[to]==-1){
                fprintf(stderr,"Basic reachability %s: surface at (%d,%d) -> (%d,%d)\n",
                        l.name,graph.rows[from].left,graph.rows[from].y,graph.rows[to].left,graph.rows[to].y);
                abort();
            }
    }
    printf("%s: %d x %d, %zu safe surfaces, %zu connected points\n",
           l.name,l.w,l.h,graph.rows.size(),places.size());
}

int main(int argc,char **argv){
    assert((argc==2 || argc==3) && SDL_Init(0)==0 && world().load(nullptr));
    if(argc==3) {
        saveFolder=argv[1];
        assert(scene.init("assets/motion.bin"));
    }
    for(int s=0;s<Count;++s){
        assert(level(s).blockout==(s==Canal||s==Steps||s==Choir));
        if(s==Steps){
            auto abyss=level(Steps);
            assert(abyss.count<Level::maxBlocks);
            abyss.blocks[abyss.count++]=Special::hatch;
            graphs[s].build(abyss,0);
        }else graphs[s].build(level(s),0);
    }
    reachability(Canal,{{6240,3200}});
    reachability(Steps,{{2820,3280}});
    reachability(Choir,{});

    Expedition a(graphs,argv[1]);
    assert(!(a.m.powers & (Abilities::Dash | Abilities::Wall)) && a.m.site==Spring);
    a.cross(2);
    assert(a.m.site==Canal);
    while(a.j.crossing || !a.m.grounded) a.tick();
    capture(a,"canal-dreno");
    a.secret(Crystal);
    a.go(6240,3200);
    capture(a,"canal-cisterna");
    a.cross(6);
    assert(a.m.site==Steps && !a.m.knows(Abilities::Dash));
    const auto *shortcut=level(Steps).find(Exit,10);
    assert(shortcut && !Crossing::available(*shortcut,a.j.flags,a.m.powers));
    a.go(2820,3280);
    capture(a,"abismo-travessia");
    a.discover(Abilities::Dash);
    assert(!(a.m.powers & (Abilities::Wall | Abilities::Pogo)));
    a.flight();
    capture(a,"abismo-fenda");

    // Spend the available Lume on the safe side of the chasm before the duel.
    for(int n=0;n<20;++n) a.tick();
    while(a.c.life.hp<a.c.life.maximum && a.c.life.energy>=Vitality::cost) {
        const int life=a.c.life.hp;
        Input heal={};
        heal.heal=true;
        for(int n=0;n<a.c.life.healTicks();++n) a.tick(heal);
        assert(a.c.life.hp==life+1);
        a.tick();
    }
    a.cross(8);
    assert(a.m.site==Choir && a.c.foe.alive() && a.c.nacar.alive());
    a.go(1780,2784);
    capture(a,"coro-nave");
    a.choir();
    auto &goal=Tale::anchors[7];
    assert(goal.site==Choir);
    a.go(goal.x,goal.y);
    capture(a,"coro-registro");
    a.cross(9);
    assert(a.m.site==Vigil && (a.j.flags & Chorus));
    a.use(Seat);
    Expedition resumed(graphs,argv[1]);
    assert(resumed.m.site==Vigil && (resumed.j.flags & (Chorus|Glass))==(Chorus|Glass));
    assert(resumed.m.knows(Abilities::Dash) && !resumed.m.knows(Abilities::Wall));
    resumed.cross(12);
    assert(resumed.m.site==Shrine);
    puts("Fresh save through Canal, Abismo and Coro; Glass, Fenda, Chorus, Vigil reload and Shrine gate OK");

    assert(resumed.j.journal.restart());
    Expedition high(graphs,argv[1]);
    high.cross(1);
    high.cross(3);
    high.use(Objective);
    high.cross(4);
    high.cross(11);
    assert(high.m.site==Shrine && (high.j.flags & Clasp) && !(high.j.flags & Chorus));
    puts("Fresh save through Atrio, Arquivo and Ponte; shrine gate with Clasp and without Chorus OK");
    scene.stream.join();
    SDL_Quit();
}
