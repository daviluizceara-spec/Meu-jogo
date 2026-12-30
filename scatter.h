#pragma once
#include <algorithm>
#include <vector>

// Composition in LDtk world pixels. No gameplay state or simulation RNG.
namespace Scatter {
struct Profile {
    int floor[8], pendant[5]; // repeated entries are selection weights
    int step, minWidth, range, density, cluster, mirror, shade;
    unsigned hue;
};
constexpr Profile profiles[]={
    {{66,66,37,38,17,67,73,69},{39,39,19,16,19},147,92,89,72,65,50,20,0xd9f5ff},
    {{15,51,52,52,57,57,57,20},{53,19,53,16,53},160,96,94,71,85,55,25,0xe6daff},
    {{70,70,71,73,17,18,20,73},{39,16,45,39,16},135,98,97,85,64,48,17,0xf1ffd7},
    {{15,15,51,20,17,87,73,15},{45,19,16,39,45},172,86,89,65,53,45,23,0xffefdd},
    {{15,85,38,18,87,20,15,38},{45,16,19,45,19},184,83,78,58,47,42,16,0xffe6cc}
};
constexpr int biome[]={0,3,3,1,3,0,2,4,3,4};
static_assert(sizeof biome/sizeof *biome==Ruins::Count,"Assign each room a biome");
struct Zone { int room,x,y,w,h,percent; };
constexpr Zone masks[]={
    {3,624,2016,615,348,0},{3,1230,3504,605,430,0},{5,2720,866,300,318,0},
    {6,1620,830,1200,1280,38},{7,4080,703,1390,1050,47},{1,1490,485,459,579,0},
    {0,1190,928,453,360,0},{0,795,1290,409,234,48},{0,2280,120,1430,700,146},
    {1,1280,737,580,580,0},{2,1800,840,2210,400,42},{3,1790,1120,900,440,165},
    {4,1090,1616,480,500,0},{5,3300,850,1200,1400,145},{6,2690,340,790,380,0},
    {6,660,1456,950,690,145},{7,1140,2020,3070,645,0},{8,2580,750,510,436,0},
    {9,410,620,2020,860,0},
    {0,2750,1450,390,243,0},{0,2050,1250,170,124,0},{3,2340,1510,226,261,0},
    {6,255,1410,428,265,0},{6,1070,770,337,284,0},{6,1300,2100,340,260,0},
    {6,2560,1250,459,270,0},{8,1718,700,212,239,0},{8,300,950,245,270,0}
};
enum Face { Ground, Ceiling, LeftWall, RightWall };
struct Pin { int room,id,x,y,width; Face face; };
// Signed width mirrors a cutout. Pins win over random candidates but still require support.
constexpr Pin pins[]={{0,39,1700,144,174,Ceiling},{6,71,1705,1920,-128,Ground}};
inline unsigned mix(unsigned a){
    a^=a>>16; a*=0x7feb352du; a^=a>>15; a*=0x846ca68bu; return a^(a>>16);
}
inline float perlin(unsigned seed,float x,float y){
    int i=int(x), j=int(y);
    x-=i; y-=j;
    auto dot=[&](int u,int v){
        unsigned h=mix(seed^(i+u)*73856093u^(j+v)*19349663u);
        float a=x-u,b=y-v;
        if(h&1)a=-a;
        if(h&2)b=-b;
        return h&4?(a+b)*.70710678f:(h&8?a:b);
    };
    auto fade=[](float t){return t*t*t*(t*(t*6-15)+10);};
    auto lerp=[](float a,float b,float t){return a+(b-a)*t;};
    return lerp(lerp(dot(0,0),dot(1,0),fade(x)),lerp(dot(0,1),dot(1,1),fade(x)),fade(y));
}
struct Stamp {
    int id,x,y,w,h;
    Face face;
    unsigned tint;
    int top()const{return face==Ground?y-h:y;}
    int half()const{return abs(w)/2;}
    bool intersects(int a,int b,int dx,int dy)const{
        return x+half()>a && x-half()<a+dx && top()+h>b && top()<b+dy;
    }
};
inline bool clear(int s,const Stamp &p){
    auto &l=Ruins::level(s);
    if(p.x-p.half()<0||p.x+p.half()>l.w||p.top()<0||p.top()+p.h>l.h)return false;
    for(int i=0;i<l.count;i++){
        auto &b=l.blocks[i];
        if(p.intersects(b.x,b.y,b.w,b.h))return false;
    }
    for(int i=0;i<l.n;i++){
        auto &a=l.points[i];
        if(p.intersects(a.x-156,a.y-315,312,380))return false;
    }
    for(auto &a:Tale::anchors)
        if(a.site==s && p.intersects(a.x-175,a.y-330,350,390))return false;
    for(auto &z:masks)
        if(s==z.room&&!z.percent&&p.intersects(z.x,z.y,z.w,z.h))return false;
    return true;
}
inline bool supported(const Block &b,const Stamp &p){
    if(p.face==Ground||p.face==Ceiling)
        return p.x-p.half()>=b.x&&p.x+p.half()<=b.x+b.w&&
            (p.face==Ground?p.y==b.y:!b.ledge&&p.y==b.y+b.h);
    return !b.ledge&&p.y>=b.y&&p.y+p.h<=b.y+b.h&&
        (p.face==LeftWall?p.x-p.half()==b.x+b.w:p.x+p.half()==b.x);
}
struct Garden {
    bool enabled=true;
    std::vector<std::vector<Stamp>> rooms;
    void build(const Gallery &g,unsigned seed=0x7149ab){
        rooms.resize(Ruins::world().levels.size());
        for(int s : Ruins::world().rooms){
            auto &l=Ruins::level(s);
            auto &out=rooms[s]; out.clear();
            auto &cfg=profiles[biome[Ruins::profileOf(s)]];
            unsigned key=mix(seed+Ruins::roomSeed(s));
            auto add=[&](int id,int x,int y,int w,Face f,unsigned tint){
                auto &sprite=g.art[id];
                Stamp p{id,x,y,w,abs(w)*sprite.h/sprite.w,f,tint};
                if(!clear(s,p))return false;
                if(!std::any_of(l.blocks,l.blocks+l.count,[&](const Block &b){return supported(b,p);}))return false;
                for(auto &q:out){
                    if(q.intersects(x-p.half()-24,p.top()-20,abs(w)+48,p.h+40))return false;
                    if(q.id==id&&abs(x-q.x)<602&&abs(y-q.y)<(id==56?770:500))return false;
                }
                out.push_back(p); return true;
            };
            for(auto &p:pins)if(p.room==s)add(p.id,p.x,p.y,p.width,p.face,0xffffff);
            for(int n=0;n<l.count;n++){
                auto &b=l.blocks[n];
                if(b.x<0||b.y<0||b.x>=l.w||b.y>=l.h)continue;
                for(Face f:{Ground,Ceiling,LeftWall,RightWall}){
                    bool wall=f>=LeftWall;
                    if((b.ledge&&f!=Ground)||(wall&&s!=Ruins::Garden&&s!=Ruins::Steps&&s!=Ruins::Spring))continue;
                    int length=wall?b.h:b.w;
                    for(int offset=0;offset+cfg.minWidth<=length;offset+=cfg.step){
                        unsigned r=mix(key^b.x*311u^b.y*1999u^offset*29u^unsigned(f));
                        auto rand=[&](int limit){r=mix(r+1);return int(r%limit);};
                        int span=std::min(length-offset,cfg.minWidth+rand(cfg.range));
                        int pos=offset+rand(std::min(cfg.step/2,length-offset-span)+1);
                        int x=wall?(f==LeftWall?b.x+b.w+span/2:b.x-span/2):b.x+pos+span/2;
                        int y=wall?b.y+pos:b.y+(f==Ground?0:b.h);
                        if(x<0)continue;
                        float patch=perlin(key,x/536.f,y/483.f)+.34f*perlin(key+1,x/221.f,y/205.f);
                        float density=cfg.density+patch*cfg.cluster;
                        for(auto &z:masks)if(z.room==s&&x>=z.x&&x<z.x+z.w&&y>=z.y&&y<z.y+z.h)
                            density*=z.percent*.01f;
                        if(rand(100)>=density*(wall?.61f:b.ledge?.52f:1.f))continue;
                        int value=255-rand(cfg.shade);
                        unsigned color=0;
                        for(int k:{0,8,16})color|=((((cfg.hue>>k)&255)*value/255)<<k);
                        bool flip=wall?f==RightWall:rand(100)<cfg.mirror;
                        for(int attempt=0;attempt<4;attempt++){
                            int id=wall?56:f==Ceiling?cfg.pendant[rand(5)]:cfg.floor[rand(8)];
                            if((s==Ruins::Spring||y<1820)&&(id==67||id==69))id=38;
                            if(s==Ruins::Steps&&f==Ground&&patch>.17f&&!attempt)id=57;
                            if(add(id,x,y,flip?-span:span,f,color)||wall)break;
                        }
                    }
                }
            }
            std::sort(out.begin(),out.end(),[](const Stamp&a,const Stamp&b){return a.x<b.x;});
        }
    }
    void draw(Gallery &g)const{
        if(!enabled)return;
        auto &v=g.view;
        auto &list=rooms[g.site];
        int end=v.cx+int(width/v.zoom)+128,bottom=v.cy+int(height/v.zoom);
        auto it=std::lower_bound(list.begin(),list.end(),v.cx-128,[](const Stamp&p,int x){return p.x<x;});
        unsigned saved=g.tint;
        for(;it!=list.end()&&it->x<=end;++it){
            auto &p=*it;
            if(p.top()>bottom+20||p.top()+p.h<v.cy-20)continue;
            g.tint=p.tint;
            int dx=p.face==LeftWall?-12:p.face==RightWall?12:0;
            g.put(p.id,p.x+dx,p.y+(p.face==Ground?11:p.face==Ceiling?-10:0),p.w,235,1,0,p.face!=Ground);
        }
        g.tint=saved;
    }
};
}
