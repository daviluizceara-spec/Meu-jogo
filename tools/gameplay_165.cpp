#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../fauna_range.h"
#include <cassert>
#include <sys/stat.h>

static Room scene;
static unsigned pixels[width*height];

static void capture(const char *dir,const char *label){
    char path[1024];
    snprintf(path,sizeof path,"%s/%s.ppm",dir,label);
    auto f=fopen(path,"wb");
    assert(f);
    fprintf(f,"P6\n960 540\n255\n");
    for(int y=0;y<height;y+=2){
        unsigned char line[960*3];
        for(int x=0;x<width;x+=2){
            auto p=pixels[y*width+x];
            line[x/2*3]=p>>16; line[x/2*3+1]=p>>8; line[x/2*3+2]=p;
        }
        assert(fwrite(line,sizeof line,1,f)==1);
    }
    assert(!fclose(f));
}

int main(int argc,char **argv){
    assert(argc==3 && !SDL_Init(0) && Ruins::world().load(nullptr));
    assert(Interface::kit().load()&&scene.init("assets/motion.bin"));
    Journey j;Combat c;Motion m;
    j.begin(c,m,argv[1]);
    auto &jrn=j.journal;
    assert(jrn.available);
    int seen[3]{},count=0;
    bool engaged[3]{};
    for(int site=0;site<Ruins::Count;++site) {
        const auto &level=Ruins::level(site);
        j.enter(c,m,site,175,1184,true);
        for(int k=0;k<j.wild.count;++k){
            const auto start=j.wild.enemies[k];
            assert(level.supports(start.x,start.y));
            ++seen[start.species];++count;
            if(engaged[start.species])continue;
            int mx=int(start.x)-146, my=int(start.y);
            j.enter(c,m,site,mx,my,true);
            j.fade=0;
            assert(scene.stream.prime(site,false));
            for(int i=0;i<95;++i){
                if(i==45)
                    j.step(c,m,{},Cut::Across,false);
                else j.step(c,m,{},Cut::None,false);
                const auto &foe=j.wild.enemies[k];
                if(i>7 && (foe.state==Fauna::Windup || foe.state==Fauna::Hurt || foe.state==Fauna::Active || foe.state==Fauna::Launch) && !engaged[foe.species]){
                    scene.explore(pixels,m,c,j);
                    const char *names[]={"casco","saltador","esporideo"};
                    capture(argv[2],names[foe.species]);
                    engaged[foe.species]=true;
                }
            }
            // Reset the room only after sampling its authored encounter.
            j.enter(c,m,site,175,1184,true);
        }
    }
    assert(count==6 && seen[0]==3 && seen[1]==1 && seen[2]==2);
    assert(engaged[0]&&engaged[1]&&engaged[2]);
    const auto *seat=Ruins::restPoint(Ruins::Vigil);
    j.enter(c,m,Ruins::Vigil,seat->x,seat->y,true);
    j.fade=0;
    for(int i=0;i<4;++i)j.step(c,m,{},Cut::None,false);
    j.step(c,m,{},Cut::None,true);
    assert(j.checkpoint==Ruins::Vigil && jrn.current.rest==Ruins::Vigil && !j.failed);
    assert(jrn.commit(Ruins::Vigil,Ruins::Clasp,1));
    assert(j.remember({Guardian::defeated,Guardian::core}));
    Journal reopened;
    assert(reopened.open(argv[1])&&reopened.current.rest==Ruins::Vigil&&reopened.current.story()==1);
    assert(reopened.events.count(Guardian::defeated)&&reopened.events.count(Guardian::core));
    auto current=reopened.current.revision;
    char path[1024];
    snprintf(path,sizeof path,"%s/mundo-%d.sav.tmp",argv[1],(current+1)&1);
    assert(mkdir(path,0700)==0);
    assert(!reopened.commit(Ruins::Spring,0)&&reopened.current.revision==current);
    assert(reopened.open(argv[1])&&reopened.current.revision==current&&reopened.current.rest==Ruins::Vigil);
    puts("6 campaign spawns, three species engaged and rendered; checkpoint, quest and boss reward survived reopen and write failure.");
}
