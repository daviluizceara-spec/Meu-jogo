// Stream engine frames to design_views.py. No simulation ticks between tiles.
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <cstdio>
static Room scene;
static unsigned pixels[width*height];
int main(){
    assert(Ruins::world().load(nullptr)&&scene.init("assets/motion.bin"));
    const int focus[][2]={{288,1456},{1504,1280},{2336,1184},{2032,1728},{1576,2080},
                           {2648,1152},{2320,2128},{2544,2608},{1616,928},{1760,1184}};
    for(int s=0;s<Ruins::Count;++s){
        auto &l=Ruins::level(s);
        Motion m; Journey j; Combat c;
        assert(l.supports(focus[s][0],focus[s][1]));
        j.enter(c,m,s,focus[s][0],focus[s][1],true);
        m.time=1.125f;
        auto capture=[&](int x,int y){
            printf("%d %d %d %d %d\n",s,l.w,l.h,x,y);
            assert(fwrite(pixels,sizeof pixels,1,stdout)==1);
        };
        scene.explore(pixels,m,c,j);
        capture(-1,-1);
        // 25% overlap, 2880 x 1620 camera, align to integer screen pixels.
        for(int y=0;;y+=1215){
            for(int x=0;;x+=2160){
                m.cam=x; m.camY=y;
                scene.draw(pixels,m,&c,0,false,&j);
                capture(x,y);
                if(x+2880>=l.w)break;
            }
            if(y+1620>=l.h)break;
        }
    }
}
