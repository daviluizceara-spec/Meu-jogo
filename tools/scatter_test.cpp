#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>

static Room scene;
static unsigned frame[width*height];
static const int views[][3]={{0,288,1456},{1,1504,1280},{2,2912,1184},{3,2032,1728},{4,1576,2080},
    {5,2648,1152},{6,2112,2128},{7,4576,1888},{8,1444,928},{9,1760,1184}};
static unsigned check(){
    unsigned hash=0;
    for(int s=0;s<Ruins::Count;s++){
        auto &l=Ruins::level(s);
        auto &list=scene.decor.rooms[s];
        for(auto &p:list){
            assert(Scatter::clear(s,p));
            assert(std::any_of(l.blocks,l.blocks+l.count,[&](const Block &b){return Scatter::supported(b,p);}));
            for(auto &q:list)if(&q!=&p)assert(!q.intersects(p.x-p.half(),p.top(),abs(p.w),p.h));
            for(int i:{p.x,p.y,p.w,p.h,p.id,int(p.face),int(p.tint)})hash=Scatter::mix(hash^i);
        }
    }
    return hash;
}
int main(int argc,char **argv){
    assert(Ruins::world().load(nullptr)&&scene.init("assets/motion.bin"));
    unsigned hash=check();
    for(auto &pin:Scatter::pins){
        auto &v=scene.decor.rooms[pin.room];
        assert(std::any_of(v.begin(),v.end(),[&](const Scatter::Stamp &p){return p.x==pin.x&&p.y==pin.y&&pin.id==p.id;}));
    }
    for(auto &list:scene.decor.rooms)assert(!list.empty());
    scene.decor.build(scene.gallery,42);assert(hash!=check());
    auto t=std::chrono::steady_clock::now();
    scene.decor.build(scene.gallery);
    double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
    assert(check()==hash);
    size_t bytes=sizeof(scene.decor);
    int count=0;
    for(auto &l:scene.decor.rooms){
        printf("site %d",int(&l-scene.decor.rooms));
        bytes+=l.capacity()*sizeof(Scatter::Stamp);
        count+=l.size();
        for(auto &p:l) printf(" %d@%d,%d/%d",p.id,p.x,p.y,p.face);
        puts("");
    }
    printf("%d stamps %zu bytes rebuild %.3f ms hash %x\n",count,bytes,ms,hash);
    if(argc==1)return 0;
    bool capture=argc>1;
    unsigned id=0;
    for(const auto &p:views){
        Motion m;
        assert(Ruins::level(p[0]).supports(p[1],p[2]));
        Combat c;
        Journey j;
        j.enter(c,m,p[0],p[1],p[2],true);
        double times[2][120];
        float origin=m.cam;
        for(int mode=0;mode<=1;mode++){
            scene.decor.enabled=mode;
            m.time=1.125f;
            m.cam=origin;
            scene.explore(frame,m,c,j);
            if(capture){
                char path[80];
                snprintf(path,sizeof path,"%s-%u-%d.bgra",argv[1],id,mode);
                auto out=fopen(path,"wb");assert(out);
                assert(fwrite(frame,sizeof frame,1,out)==1);
                assert(!fclose(out));
            }
        }
        // Alternate the order across frames to share timing noise.
        for(int i=0;i<120;i++)for(int k=0;k<2;k++){
            int mode=k^(i%2);
            scene.decor.enabled=mode;
            m.time=1.125f+i/60.f;
            m.cam=origin+(i<60?0:2*(i-60));
            auto start=std::chrono::steady_clock::now();
            scene.explore(frame,m,c,j);
            times[mode][i]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        }
        printf("room %d",p[0]);
        for(auto &t:times){
            int late=std::count_if(t,t+120,[](double value){return value>1000./60;});
            std::sort(t,t+120);
            printf(" p50 %.2f p95 %.2f late %d/120",t[60],t[114],late);
        }
        putchar('\n'); ++id;
    }
}
