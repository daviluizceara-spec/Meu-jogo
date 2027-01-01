#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <cstdint>
// Portable visual math only; engine owns collision, player physics, progression and controls.
namespace travessia { namespace corda {
constexpr float pi=3.14159265358979323846f;
struct V { float x,y; };
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y};}
inline V operator*(V a,float s){return {a.x*s,a.y*s};}
inline float len(V a){return std::sqrt(a.x*a.x+a.y*a.y);}
inline V unit(V a){float l=len(a);return l>1e-5f?a*(1.f/l):V{0,-1};}
inline float clamp(float x,float a,float b){return std::max(a,std::min(b,x));}
inline float smooth(float v){v=clamp(v,0,1);return v*v*(3-2*v);}
inline V lerp(V a,V b,float t){return a+(b-a)*t;}
// Two-bone visual IK, target clamped to reach, bendSide changes elbow direction.
struct IK {V elbow,hand;};
inline IK solve(V shoulder,V target,float a,float b,float bendSide){
 a=std::max(.01f,a);b=std::max(.01f,b);
 V d=unit(target-shoulder);float r=clamp(len(target-shoulder),::fabsf(a-b)+.001f,a+b-.001f);
 float x=(a*a-b*b+r*r)/(2*r);float h=std::sqrt(std::max(0.f,a*a-x*x));
 V n={-d.y,d.x};return {shoulder+d*x+n*(h*bendSide),shoulder+d*r};
}
// Cosmetic catenary approximation. Endpoint hand is solved visual socket; no slack loop when taut.
template<unsigned N=24> inline std::array<V,N+1> curve(V hand,V anchor,float sag,float phase,float tension){
 std::array<V,N+1> out;V d=anchor-hand,n=unit(V{-d.y,d.x});
 float slack=1-clamp(tension,0,1);
 for(unsigned i=0;i<=N;i++){float u=float(i)/N;float w=4*u*(1-u);
 out[i]=lerp(hand,anchor,u)+V{0,sag*slack*w}+n*(std::sin(phase+u*6.f)*w*slack*2.f);}
 out[0]=hand;out[N]=anchor;return out;
}
enum class State { Ready, Cast, Catch, Swing, Release, Recover, Pull, Fail };
// Independent body tracks: angles relative to neutral down/up as documented in rig manifest.
struct Pose {float torso,head,frontThigh,frontShin,backThigh,backShin,cloak;};
inline Pose mix(Pose a,Pose b,float t){t=smooth(t);
 return {a.torso+(b.torso-a.torso)*t,a.head+(b.head-a.head)*t,a.frontThigh+(b.frontThigh-a.frontThigh)*t,a.frontShin+(b.frontShin-a.frontShin)*t,a.backThigh+(b.backThigh-a.backThigh)*t,a.backShin+(b.backShin-a.backShin)*t,a.cloak+(b.cloak-a.cloak)*t};
}
inline Pose swing(float angle,float angularSpeed,double t){
 float a=clamp(angle,-1.25f,1.25f),v=clamp(angularSpeed,-3,3);
 float lag=std::sin(float(t)*6.f)*.07f;
 return {.16f*a+.06f*v,-.09f*a,.38f+.38f*a,.27f-.23f*a,-.35f+.32f*a,.45f-.2f*a,-.32f*v+.18f*a+lag};
}
inline float drawProgress(float elapsed,float duration){return smooth(elapsed/std::max(.001f,duration));}
}}
