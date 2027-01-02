#pragma once
#include <cmath>
#include <algorithm>
namespace TravessiaAnim {
// C1 monotonic Hermite interpolation: no unintentional stop at every pose, no overshoot.
// Time coordinates need not be equally spaced. An authored extremum/hold has zero tangent.
inline float unit(float x){return std::max(0.f,std::min(1.f,x));}
inline float slope(float d0,float d1,float h0,float h1) {
    if(d0*d1<=0.f || h0<=0.f || h1<=0.f) return 0.f;
    float w0=2*h1+h0,w1=h1+2*h0;
    return (w0+w1)/(w0/d0+w1/d1);
}
inline float cubic(float a,float b,float ma,float mb,float h,float u){
    u=unit(u); float u2=u*u,u3=u2*u;
    float x=(2*u3-3*u2+1)*a+(u3-2*u2+u)*h*ma+
            (-2*u3+3*u2)*b+(u3-u2)*h*mb;
    return std::max(std::min(a,b),std::min(std::max(a,b),x));
}
inline float smooth(float u){u=unit(u);return u*u*(3-2*u);}
struct Gait { float offset,lift; bool support; };
// Phase is visual, derived from the existing movement clock. Never move collision roots.
inline Gait gait(float phase, float reach,float lift,float stance=.58f){
    float p=phase-std::floor(phase);
    if(p<stance) return {reach*(1-2*p/stance),0,true};
    float u=(p-stance)/(1-stance);
    // Match contact velocities for the stride, arc only when airborne.
    return {-reach+2*reach*smooth(u)-2*reach*(1-stance)/stance*u*(1-u)*(1-2*u),lift*::sinf(3.14159265f*u)*::sinf(3.14159265f*u),false};
}
inline float npcRowShift(float x,float row,float phase,float strength){
    // Feet stay fixed, head shifts as a rigid band, hem follows with phase delay.
    float pin=smooth((.95f-row)/.24f);
    float shoulder=std::exp(-22.f*(row-.39f)*(row-.39f));
    float cloth=std::exp(-18.f*(row-.66f)*(row-.66f));
    float head=1.f-smooth((row-.24f)/.14f);
    float local=smooth((.62f-x)/.42f);
    return pin*strength*(.22f*head*std::sin(phase)+.49f*shoulder*std::sin(phase-.4f)+.65f*cloth*local*std::sin(phase-.95f));
}
}
