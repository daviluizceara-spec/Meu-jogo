#pragma once
#include <algorithm>
#include <cmath>
namespace trav_ui {
struct Rect {int x,y,w,h;};
inline float clamp01(float p){if(!std::isfinite(p))return 0;return std::max(0.f,std::min(1.f,p));}
inline int hpCount(int max){return std::max(0,std::min(8,max));}
inline Rect hpSlot(int n){return {184+n*39,56,32,64};}
inline Rect lumeSlot(int n){return {188+n*25+(n/2)*11,136,19,34};}
inline float slotFill(float shown,int n){return clamp01(shown-float(n));}
struct BossWidths {int fill,loss;bool visible;};
inline BossWidths bossWidths(bool active,float shown,float lost,int maximum,int width=1080){
 if(!active||maximum<=0||width<=0)return {0,0,false};
 int hp=int(clamp01(shown/maximum)*width+.5f);
 int delayed=int(clamp01(lost/maximum)*width+.5f);
 return {hp,std::max(hp,delayed),true};
}
}
