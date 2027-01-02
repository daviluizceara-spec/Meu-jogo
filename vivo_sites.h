#pragma once
#include "region.h"

namespace Vivo {
struct Waterfall { int x, lip, basin, w; };
constexpr Waterfall springs[]={{1930,928,1344,152},{3130,736,1664,124}};
constexpr Waterfall canals[]={{1000,1936,2496,174},{4575,1216,2112,134},{6960,2352,2976,150}};
constexpr Waterfall terrace[]={{1728,950,1120,68}};
inline const Waterfall *waterSources(int site,unsigned &count) {
    if(Ruins::prologueRoom(site)==2){count=1;return terrace;}
    count=site==Ruins::Spring?2:site==Ruins::Canal?3:0;
    return site==Ruins::Spring?springs:canals;
}
inline int profile(int site) {
    const int intro=Ruins::prologueRoom(site);
    if(intro>=0)return intro==2?0:2;
    constexpr int rooms[]={0,2,1,1,2,0,3,2,1,4};
    return unsigned(site)<Ruins::Count?rooms[site]:-1;
}

}
