#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>
// Independent C++11 core. Coordinates in world pixels, time in seconds.
// No allocations, graphics or audio dependencies; drive from engine's monotonic simulation clock.
namespace travessia { namespace vivo {
constexpr float tau=6.2831853071795864769f;
inline float clamp01(float a){return std::max(0.f,std::min(1.f,a));}
inline float fract(float a){return a-std::floor(a);}
inline float smooth(float a){a=clamp01(a);return a*a*(3.f-2.f*a);}
inline float hash(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return float(x&0xffffffu)/16777216.f;}
struct Vec{float x,y;};
struct Wind {float lateral, gust;};
inline Wind wind(double seconds,float seed,float strength=1.f){
 float t=float(std::fmod(seconds,120.0));
 float gust=.55f+.22f*::sinf(t*tau/12.f+seed)+.12f*::sinf(t*tau/5.f+seed*.47f);
 return {strength*(.55f*::sinf(t*tau/4.f+seed)+.24f*::sinf(t*tau/2.f+seed*.71f))*gust, gust};
}
inline Vec deform(float u,float v,float w,float h,double seconds,float seed,float amplitude,bool hanging){
 float q=hanging?v:1.f-v;float p=q*q;
 Wind a=wind(seconds,seed);
 // Anchored edge never travels; body curves rather than pivoting rigidly.
 return {u*w+amplitude*p*(a.lateral+.15f*::sinf(float(seconds)*tau/3.f-v*2.f+seed)),v*h+amplitude*.08f*p*::sinf(float(seconds)*tau/4.f+u*1.5f+seed)};
}
template<unsigned Rows=12,unsigned Cols=2> struct Mesh{
 static constexpr unsigned nv=(Rows+1)*(Cols+1), ni=Rows*Cols*6;
 std::array<Vec,nv> pos,uv;std::array<int,ni> indices;
 void update(float w,float h,double t,float seed,float amp,bool hanging){
  for(unsigned r=0;r<=Rows;r++)for(unsigned c=0;c<=Cols;c++){unsigned i=r*(Cols+1)+c;float u=float(c)/Cols,v=float(r)/Rows;uv[i]={u,v};pos[i]=deform(u,v,w,h,t,seed,amp,hanging);}
  unsigned i=0;for(unsigned r=0;r<Rows;r++)for(unsigned c=0;c<Cols;c++){int a=r*(Cols+1)+c,b=a+1,d=a+Cols+1,e=d+1;indices[i++]=a;indices[i++]=b;indices[i++]=e;indices[i++]=a;indices[i++]=e;indices[i++]=d;}
 }
};
inline float pendulum(double t,float phase,float amplitude,float period){return amplitude*::sinf(float(t)*tau/period+phase);}
inline float light(double t,float seed){return .84f+.09f*::sinf(float(t)*tau/2.f+seed)+.06f*::sinf(float(t)*tau/.75f+seed*.73f);}
inline float waterPhase(double t,float speed){double x=t*double(speed);return float(x-std::floor(x));}
inline Vec waterSample(float u,float v,double t,float speed,float seed){
 return {u+.018f*::sinf(v*6.f+float(t)*tau/2.f+seed),fract(v-waterPhase(t,speed))};
}
struct Particle {Vec position;float angle,alpha;};
inline Particle driftingLeaf(double t,uint32_t seed,float width,float height,float lifetime){
 float p=fract(float(t/lifetime)+hash(seed));float a=smooth(p/.12f)*smooth((1.f-p)/.14f);
 return {{width*(hash(seed+1)+.09f*::sinf(tau*p+hash(seed+2)*tau)),height*p},360.f*p+hash(seed+3)*180.f,a};
}
inline Vec flutter(double t,float phase,float w,float h,float period=6.f){
 float a=float(t)*tau/period+phase;return {w*(.5f+.4f*::sinf(a)),h*(.5f+.25f*::sinf(2.f*a+.7f))};
}
inline float visibilityGain(float distance,float radius){return 1.f-smooth(distance/std::max(radius,1.f));}
inline Vec parallax(Vec camera,float factor){return {camera.x*factor,camera.y*factor};}
inline float approach(float current,float target,float dt,float halfLife){return target+(current-target)*std::exp2(-std::max(0.f,dt)/std::max(.001f,halfLife));}
}}
