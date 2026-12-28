#include "../ldtk.h"
#include "../room.h"
#include <chrono>
#include <cassert>
#include <cstdio>
#include <algorithm>
static Room scene;
static unsigned image[width*height];
static void capture(const char *tag,int index) {
    char name[160]; snprintf(name,sizeof name,"%s-%d.bgra",tag,index);
    FILE *out=fopen(name,"wb");assert(out);
    assert(fwrite(image,sizeof image,1,out)==1);fclose(out);
}
int main(int argc,char **argv){
    using namespace Ruins;
    assert(world().load(nullptr)&&scene.init("assets/motion.bin"));
    if(auto preset=getenv("TRAV_LIGHT_QUALITY")){
        int quality=atoi(preset);
        assert(quality>=0&&quality<=3);
        scene.lighting.cfg.quality=quality;
    }
    const int points[][3]={{0,288,1456},{0,2070,2774},{0,2460,2520},{5,1990,2112},{7,2544,2608},{2,2912,1184}};
    int id=0;
    for(auto &p:points){
        Motion m; Combat c; Journey j;
        j.enter(c,m,p[0],p[1],p[2],true);
        m.time=1.25f;
        scene.explore(image,m,c,j);
        printf("view %d camera %.0f %.0f ",id,m.cam,m.camY);
        if(argc>1) capture(argv[1],id);
        std::vector<double> ms;
        float x=m.cam;
        for(int f=0;f<120;f++){
            m.time=1.25f+f/60.f;
            m.cam=x+(f<60?0:(f-60)*2);
            auto a=std::chrono::steady_clock::now();
            scene.explore(image,m,c,j);
            ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count());
        }
        auto over=std::count_if(ms.begin(),ms.end(),[](double t){return t>1000./60;});
        std::sort(ms.begin(),ms.end());
        printf("median %.3f p95 %.3f max %.3f ms over-budget %d/120\n",ms[60],ms[114],ms.back(),int(over));
        id++;
    }
}
