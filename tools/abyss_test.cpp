// Run from the game directory. An optional directory receives SDL game frames.
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "ruins_route.h"
#include <cassert>

static Room scene;
static unsigned pixels[width*height];

static SurfaceGraph verify(Level l,bool closed){
    if(closed) {
        assert(l.count<Level::maxBlocks);
        l.blocks[l.count++]=Special::hatch;
    }
    SurfaceGraph graph;
    graph.build(l,0);
    std::vector<int> anchors;
    auto add=[&](int x,int y){
        assert(l.supports(x,y));
        int surface=graph.find(x,y);
        assert(surface>=0);
        anchors.push_back(surface);
    };
    for(int i=0;i<l.n;++i){
        const auto &p=l.points[i];
        if(p.kind!=Jelly) add(p.x,p.y);
    }
    for(auto p:Special::anchors) if(p.place==Special::Colosso) add(p.x,p.y);
    for(auto p:{std::make_pair(2820,3280),{3072,3472},{3744,3888},{5408,5104}}) add(p.first,p.second);
    for(int from:anchors){
        auto forward=graph.next(from);
        for(int to:anchors) assert(forward[to]!=-1);
        for(int to=0;to<(int)graph.rows.size();++to)
            if(forward[to]!=-1) assert(graph.next(to)[from]!=-1);
    }
    printf("%s: %zu surveyed surfaces, %zu anchors, full return with basic jumps\n",
           closed?"Closed winch":"Open winch",graph.rows.size(),anchors.size());
    return graph;
}

static void capture(const char *folder,Journey &journey,Combat &fight,Motion &motion,
                    int x,int y,const char *name) {
    assert(level(Steps).supports(x,y));
    journey.enter(fight,motion,Steps,x,y,true);
    motion.time=2;
    motion.face=x>3700?-1:1;
    scene.explore(pixels,motion,fight,journey);
    std::string dest=std::string(folder)+"/"+name+".ppm";
    FILE *out=fopen(dest.c_str(),"wb");
    assert(out);
    fprintf(out,"P6\n%d %d\n255\n",width,height);
    unsigned char row[width*3];
    for(int y=0;y<height;++y){
        for(int x=0;x<width;++x){
            auto p=pixels[y*width+x];
            row[x*3]=p>>16; row[x*3+1]=p>>8; row[x*3+2]=p;
        }
        assert(fwrite(row,sizeof row,1,out)==1);
    }
    assert(!fclose(out));
}

int main(int argc,char **argv){
    assert((argc==1||argc==2) && SDL_Init(0)==0 && world().load("ldtk/Ruinas-do-Silencio.ldtk"));
    const auto &abyss=level(Steps);
    const auto *shortcut=abyss.find(Exit,10);
    assert(shortcut && !Crossing::available(*shortcut,0,0));
    assert(Crossing::available(*shortcut,0,Abilities::Dash));
    verify(abyss,true);
    verify(abyss,false);
    if(argc==2){
        assert(scene.init("assets/motion.bin"));
        Journey journey;
        Combat fight;
        Motion motion;
        capture(argv[1],journey,fight,motion,1696,1184,"fenda");
        capture(argv[1],journey,fight,motion,2240,2448,"terracos");
        capture(argv[1],journey,fight,motion,3744,3888,"desfiladeiro");
        capture(argv[1],journey,fight,motion,5184,3952,"colosso");
        capture(argv[1],journey,fight,motion,5520,5104,"coro");
    }
    scene.stream.join();
    SDL_Quit();
}
