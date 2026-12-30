#pragma once
#include "progression.h"

// LDtk coordinates are feet, including the top and bottom landing strips.
namespace Crossing {
using namespace Ruins;
inline bool available(const Point &p,int flags,Abilities::Mask powers=Abilities::moves,
                      const WorldEvents *events=nullptr){
    return p.kind==Exit && p.open(flags,events) && (powers & p.need) == p.need;
}
inline bool crosses(const Point &p,const Motion &m,float lastY,Input in){
    float dx=m.x-p.x;
    if(p.side==Left||p.side==Right){
        int d=p.side==Right?1:-1;
        return dx*d>=-4 && m.y<=p.y+1 && m.y>=p.y-p.h+Motion::tall-8 &&
            (m.vx*d>55 || in.axis*d>.2f);
    }
    if(fabsf(dx)>p.w*.5f-Motion::half)return false;
    if(p.side==Top)return m.vy < -50 && m.y<=Motion::tall+68;
    if(p.side==Bottom)return m.y>=p.y-4 &&
        (lastY<p.y-4 || in.down);
    return false;
}
inline const Point *approach(const Motion &m,int flags,const WorldEvents *events=nullptr,
                             int blocked=-1,bool predict=true){
    if(m.site<0||m.sanctum)return nullptr;
    auto &l=level(m.site);
    const Point *out=nullptr;
    float best=predict?1080.f:920.f;
    for(int i=0;i<l.n;++i){
        if(i==blocked) continue;
        const auto &p=l.points[i];
        if(!available(p,flags,m.powers,events))continue;
        if(!predict && !p.visible(flags,events))continue;
        const bool shaft=p.side==Top||p.side==Bottom;
        float x=m.x+(predict?limit(m.vx*.27f,-475,475):0);
        float y=m.y+(predict?limit(m.vy*.23f,-390,390):0);
        float dx=shaft?fmaxf(0,fabsf(x-p.x)-p.w*.42f):fabsf(x-p.x);
        float dy=shaft?fabsf(y-p.y):fmaxf(0,fmaxf(y-p.y,p.y-p.h+Motion::tall-y));
        float d=dx+dy;
        if(d<best){best=d;out=&p;}
    }
    return out;
}
inline int influence(const Point &p,const Motion &m){
    bool shaft=p.side==Top||p.side==Bottom;
    float dx=shaft?fmaxf(0,fabsf(m.x-p.x)-p.w*.42f):fabsf(m.x-p.x);
    float dy=shaft?fabsf(m.y-p.y):fmaxf(0,fmaxf(m.y-p.y,p.y-p.h+Motion::tall-m.y));
    return int(128*Motion::ease(1-(dx+dy)/920.f));
}
// 120 Hz: 100 ms out and 150 ms in. Streaming starts before this veil.
constexpr int fadeOut=12, fadeIn=18;
constexpr unsigned maxWaitMs=1200;
}
