#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace Ruins;
using Clock=std::chrono::steady_clock;
static Room scene;
static unsigned pixels[width*height];
static const int focus[][2]={{288,1456},{1504,1280},{2336,1184},{2032,1728},{1576,2080},
                           {1990,2112},{2320,2128},{2544,2608},{1616,928},{1760,1184}};
static void capture(int s,int q){
    char name[60];sprintf(name,"vfx-%c-%d.bgra",'A'+s,q);
    auto f=fopen(name,"wb");assert(f&&fwrite(pixels,1,sizeof pixels,f)==sizeof pixels);fclose(f);
}
static void individual(){
    auto &v=scene.vfx;
    assert(v.cfg.quality==2);
    Motion m;Combat c;
    v.cap=100;v.view={pixels,0,0,1};
    c.boss.x=m.x=900;c.boss.y=m.y=600;
    for(int i=0;i<Vfx::Count;i++){
        memset(pixels,0,sizeof pixels);
        v.count=0;
        auto k=Vfx::Kind(i);
        bool local=Vfx::brushes[i].space!=Vfx::World;
        auto p=v.emit(k,local?0:900,local?0:600);
        assert(p);p->t=.36f*p->life;
        v.draw(m,c,k>=Vfx::Step,0xffffff);
        int area=0;
        for(auto color:pixels)area+=color!=0;
        assert(area>0);
        printf("%s %d pixels OK\n",Vfx::brushes[i].name,area);
        v.advance(11,m);assert(v.count==(k==Vfx::Drop?1:0));
    }
    assert(!v.emit(Vfx::Leaf,-4500,-400));
    for(int i=0;i<300;++i)v.emit(Vfx::Mote,54,98);
    assert(v.count==v.cap-26);
    for(int i=0;i<300;++i)v.emit(Vfx::Shard,54,98);
    assert(v.count==v.cap);
    v.count=0;
    for(int s=0;s<Count;s++){
        auto p=level(s).find(Moth);
        if(p)printf("%c moth %d %d\n",'A'+s,p->x,p->y);
    }
    fflush(stdout);
}
static void bench(bool photos){
    int n=photos?1:90;
    double total[2]={};
    for(int s=0;s<Count;s++){
        Motion m;Journey j;Combat c;
        j.enter(c,m,s,focus[s][0],focus[s][1],true);
        int x=m.cam,y=m.camY;
        for(int mode=0;mode<2;mode++){
            int on=(mode+s)%2;
            auto &v=scene.vfx;v.cfg.quality=on*2;v.site=-2;
            double ms[90];int peak=0,late=0;
            for(int i=-6;i<n;i++){
                m.time=2.14f+i/60.f;
                m.cam=limit(x+int(255*sinf(i*.022f)),0,level(s).w-2880);
                m.camY=limit(y+int(133*sinf(i*.031f)),0,level(s).h-1620);
                auto t=Clock::now();
                scene.explore(pixels,m,c,j);
                if(i<0)continue;
                ms[i]=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
                total[on]+=ms[i];late+=ms[i]>1000./60;
                peak=std::max(peak,v.count);assert(v.count<=v.cap);
                if(photos)capture(s,on);
            }
            std::sort(ms,ms+n);
            printf("%c %s %s median %.3f ms p95 %.3f late %d/%d peak %d\n",'A'+s,level(s).name,on?"on":"off",ms[n/2],ms[int(n*.95)],late,n,peak);
            fflush(stdout);
        }
    }
    printf("Mean off %.3f / on %.3f ms, system %zu bytes\n",total[0]/(n*Count),total[1]/(n*Count),sizeof scene.vfx);
}
static void film(){
    int hits=0;bool seen[Vfx::Count]={};
    for(int s:{Spring,Canal,Garden,Bridge,Shrine}){
        Motion m;Journey j;Combat c;
        auto a=level(s).find(Moth);
        int x=focus[s][0],y=focus[s][1];
        if(s==Bridge&&a){x=a->x-303;y=a->y;}
        j.enter(c,m,s,x,y,true,s==Shrine);
        if(s==Shrine)for(int i=0;i<Guardian::intro;i++)j.step(c,m,{},Cut::None,false);
        if(s==Spring)--c.life.hp;
        int frames=s==Bridge?210:s==Shrine?155:107;
        for(int i=0;i<frames;i++){
            for(int t=0;t<2;t++){
                Input in{};
                Cut cut=Cut::None;
                if(s==Spring){in.heal=i>1&&i<49;in.axis=i>51;in.dash=i==80&&!t;}
                if(s==Canal){in.tap=i==4&&!t;in.jump=i>=4&&i<18;in.axis=i>74?1:0;}
                if(s==Garden)in.axis=i<60?1:0;
                if(s==Bridge||s==Shrine){
                    float dx=(s==Bridge?c.foe.x:c.boss.x)-m.x;
                    in.axis=fabsf(dx)>228?(dx>0?1:-1):0;
                    if(i%24==3&&!t)cut=s==Bridge&&i%48==27?Cut::Up:Cut::Across;
                }
                j.step(c,m,in,cut,false);
            }
            scene.explore(pixels,m,c,j);
            for(int p=0;p<scene.vfx.count;++p)seen[scene.vfx.pool[p].kind]=true;
            assert(fwrite(pixels,1,sizeof pixels,stdout)==sizeof pixels);
        }
        fprintf(stderr,"%c bursts %u hp %d at %.0f,%.0f\n",'A'+s,c.nextSpark/23,c.life.hp,m.x,m.y);
        hits+=c.nextSpark/23;
    }
    for(int i=0;i<Vfx::Count;i++)fprintf(stderr,"%s %s\n",Vfx::brushes[i].name,seen[i]?"seen":"absent");
    assert(hits>0);
}
static void isolate(){
    auto &v=scene.vfx;
    auto &lights=scene.lighting.cfg;
    Ink screen{pixels,0,0,Room::zoom};
    for(int site=0;site<Count;site++){
        Motion m;Combat c;Journey j;
        j.enter(c,m,site,focus[site][0],focus[site][1],true);
        screen.cx=int(m.cam);screen.cy=int(m.camY);
        unsigned reference=0;
        double sim=0,render=0;
        for(int q:{1,2,2}){
            v.site=-2;v.cfg.quality=q;
            for(int i=0;i<=120;i++){
                m.time=i/60.f;
                auto a=Clock::now();
                v.update(screen,m,c,lights);
                auto b=Clock::now();
                v.draw(m,c,false,0xffffff);v.draw(m,c,true,0xffffff);
                auto end=Clock::now();
                if(q==2&&i){
                    sim+=std::chrono::duration<double,std::micro>(b-a).count();
                    render+=std::chrono::duration<double,std::micro>(end-b).count();
                }
                assert(v.count<=v.cap);
            }
            unsigned hash=v.seed;
            for(int i=0;i<v.count;i++)hash=hash*33u+unsigned(v.pool[i].kind)+unsigned(int(v.pool[i].x));
            if(q==2){
                if(reference)assert(reference==hash);
                reference=hash;
            }
        }
        printf("%c reduced/full budget and repeat OK, update %.2f us draw %.2f us\n",'A'+site,sim/240,render/240);
    }
    Motion m; Combat c;Journey j;
    j.enter(c,m,Bridge,2570,1184,true);
    v.site=-2;screen.cx=m.cam;screen.cy=m.camY;
    v.update(screen,m,c,lights);
    for(auto material:{Combat::Shell,Combat::Pearl,Combat::Armour}){
        v.count=0;
        c.burstAt({m.x+172,m.y-164});
        c.material=material;
        v.update(screen,m,c,lights);
        int n=v.count;
        assert(n>=9&&v.pool[n-1].kind==Vfx::Wave);
        v.update(screen,m,c,lights);
        assert(n==v.count);
    }
    puts("Three impact materials, hit-stop deduplication OK");
}
int main(int argc,char **argv){
    assert(!SDL_Init(0)&&world().load(nullptr)&&scene.init("assets/motion.bin"));
    if(argc>1&&strcmp(argv[1],"film")==0)film();
    else{individual();if(argc==1)isolate();bench(argc>1);}
    scene.gallery.join();SDL_Quit();
}
