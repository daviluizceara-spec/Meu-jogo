#pragma once
#include "region.h"

namespace Vivo {
struct Waterfall { int x, lip, basin, w; };
constexpr Waterfall springs[]={{1458,790,1456,165},{2675,1320,2260,124}};
constexpr Waterfall canals[]={{1000,1500,2496,174},{4575,1550,2420,134},{6960,1880,3136,177}};
inline const Waterfall *waterSources(int site,unsigned &count) {
    count=site==Ruins::Spring?2:site==Ruins::Canal?3:0;
    return site==Ruins::Spring?springs:canals;
}
inline int profile(int site) {
    constexpr int rooms[]={0,2,1,1,2,0,3,2,1,4};
    return unsigned(site)<Ruins::Count?rooms[site]:-1;
}

}
