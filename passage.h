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
inline const Point *approach(const Motion &m,int flags,const WorldEvents *events=nullptr,int blocked=-1){
    if(m.site<0||m.sanctum)return nullptr;
    auto &l=level(m.site);
    const Point *out=nullptr;
    float best=660;
    for(int i=0;i<l.n;++i){
        if(i==blocked) continue;
        auto &p=l.points[i];
        if(!available(p,flags,m.powers,events))continue;
        float d=fabsf(m.x+m.vx*.16f-p.x)+fabsf(m.y+m.vy*.12f-p.y);
        if(d<best){best=d;out=&p;}
    }
    return out;
}
// 120 Hz simulation. Nearest integral ticks to 180 and 220 ms.
constexpr int fadeOut=22, fadeIn=26;
}
