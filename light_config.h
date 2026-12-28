#pragma once
#include <vector>
#include <cstring>
#include <cstdio>
#ifdef _WIN32
#include <SDL2/SDL_filesystem.h>
#include <SDL2/SDL_rwops.h>
asm(".section .rdata,\"dr\"");
#else
asm(".section .rodata");
#endif
asm(".balign 16\ntravLightConfig:\n.incbin \"lighting.cfg\"\n.byte 0\n.text");
extern "C" const char travLightConfig[];
namespace Light {
inline float lampSwing(float time){return .08749f*sinf(time*1.73f);}
struct Palette { unsigned far=0xffffff, ground=0xffffff, near=0xffffff, fog=0xffffff; };
struct Point { int site,x,y,r; unsigned color; float power, decay, bloom; };
struct Beam { int site,x,y,drift,length,r; float power; };
struct Pool { int site,x,y,r,depth; float opacity; };
struct Object { int site,x,y,w,h; };
struct Config {
    int quality=2;
    float softness=54, shadow=.7f, ao=.65f, mist=.75f, rays=1, bloom=.85f, reflection=1, noise=.08f;
    Palette rooms[Ruins::Count];
    std::vector<Point> lights;
    std::vector<Beam> beams;
    std::vector<Pool> pools;
    std::vector<Object> objects;
    Point bounce{-1,0,0,222,0xa4d7f5,.19f,2,0};
    static bool unit(float f){return f>=0 && f<=1;}
    bool parse(const char *s){
        while(*s){
            size_t n=strcspn(s,"\n");
            if(n>=240)return false;
            char line[240]={}; memcpy(line,s,n); s+=n; if(*s)s++;
            if(!n||line[0]=='#'||line[0]=='\r')continue;
            int site; Point p{}; Beam b{}; Object o{}; Pool w{}; Palette pal;
            if(sscanf(line,"quality %d",&quality)==1){
                if(quality<0||quality>3)return false;
            }else if(sscanf(line,"effects %f %f %f %f %f %f %f %f",&softness,&shadow,&ao,&mist,&rays,&bloom,&reflection,&noise)==8){
                if(!(softness>=4&&softness<=240)||!unit(shadow)||!unit(ao)||!unit(mist)||!unit(rays)||!unit(bloom)||!unit(reflection)||!unit(noise))return false;
            }else if(sscanf(line,"room %d %x %x %x %x",&site,&pal.far,&pal.ground,&pal.near,&pal.fog)==5){
                if(unsigned(site)>=Ruins::Count)return false;
                rooms[site]=pal;
            }else if(sscanf(line,"point %d %d %d %d %x %f %f %f",&p.site,&p.x,&p.y,&p.r,&p.color,&p.power,&p.decay,&p.bloom)==8){
                if(!valid(p.site,p.x,p.y,p.r)||!unit(p.power)||!unit(p.bloom)||!(p.decay>=1&&p.decay<=8)||lights.size()>=256)return false;
                lights.push_back(p);
            }else if(sscanf(line,"bounce %d %x %f %f",&p.r,&p.color,&p.power,&p.decay)==4){
                if(!valid(0,0,0,p.r)||!unit(p.power)||!(p.decay>=1&&p.decay<=8))return false;
                bounce=p;
            }else if(sscanf(line,"beam %d %d %d %d %d %d %f",&b.site,&b.x,&b.y,&b.drift,&b.length,&b.r,&b.power)==7){
                if(!valid(b.site,b.x,b.y,b.r)||b.length<=0||b.length>16000||b.drift < -8000||b.drift>8000||!unit(b.power)||beams.size()>=128)return false;
                beams.push_back(b);
            }else if(sscanf(line,"block %d %d %d %d %d",&o.site,&o.x,&o.y,&o.w,&o.h)==5){
                if(!valid(o.site,o.x,o.y,o.w)||o.h<1||o.h>4096||objects.size()>=256)return false;
                objects.push_back(o);
            }else if(sscanf(line,"water %d %d %d %d %d %f",&w.site,&w.x,&w.y,&w.r,&w.depth,&w.opacity)==6){
                if(!valid(w.site,w.x,w.y,w.r)||w.depth<1||w.depth>512||!unit(w.opacity)||pools.size()>=64)return false;
                pools.push_back(w);
            }else return false;
        }
        return true;
    }
    static bool valid(int s,int x,int y,int r){
        return unsigned(s)<Ruins::Count && x>=-32000&&x<=64000&&y>=-32000&&y<=64000&&r>0&&r<=2048;
    }
    void load(){
        if(!parse(travLightConfig)){quality=0;return;}
#ifdef _WIN32
        char *dir=SDL_GetBasePath();
        std::string path=std::string(dir?dir:"")+"lighting.cfg";
        SDL_free(dir);
        if(auto f=SDL_RWFromFile(path.c_str(),"rb")){
            auto n=SDL_RWsize(f);
            if(n>0 && n<=65536){
                std::vector<char> buf(n+1);
                Config alt;
                if(SDL_RWread(f,buf.data(),1,n)==size_t(n)&&alt.parse(buf.data()))*this=std::move(alt);
            }
            SDL_RWclose(f);
        }
#endif
    }
};
}
