#pragma once
#include <cstdlib>
#include <cmath>
#include <type_traits>
#include <array>
#include <algorithm>
#include "third_party/tweeny/easing.h"

namespace UiAnim {
enum class Ease { Linear, In, Out, InOut };
inline float sample(float a,float b,double progress,Ease ease=Ease::Out){
    const float t=float(std::max(0.0,std::min(1.0,progress)));
    if(t<=0)return a;
    if(t>=1)return b;
    switch(ease){
        case Ease::Linear:return tweeny::easing::linear.run(t,a,b);
        case Ease::In:return tweeny::easing::quadraticIn.run(t,a,b);
        case Ease::InOut:return tweeny::easing::cubicInOut.run(t,a,b);
        default:return tweeny::easing::cubicOut.run(t,a,b);
    }
}
inline float reveal(double time,double duration,Ease ease=Ease::Out){
    return sample(0,1,time/duration,ease);
}
inline float envelope(double left,double duration,double intro,double outro,bool reduced=false){
    if(left<=0)return 0;
    if(reduced)return 1;
    return std::min(reveal(duration-left,intro),reveal(left,outro,Ease::InOut));
}
inline double fromTicks(int ticks){return ticks*(1000.0/120.0);}

// N channels play together. Owners call advance with elapsed milliseconds.
// Stages are fixed storage. Retargeting samples the current value in place.
template<unsigned N,unsigned Capacity=4> struct Track {
    using Value=std::array<float,N>;
    struct Stage { Value target; double ms; Ease easing; };
    Value value{}, atStart{};
    std::array<Stage,Capacity> stages{};
    unsigned current=0,count=0;
    double elapsed=0;

    bool active()const{return current<count;}
    void cancel(){current=count=0;elapsed=0;}
    void set(Value v){cancel();value=atStart=v;}
    void settle(){if(active())value=stages[count-1].target;cancel();}
    bool append(Value v,double ms,Ease ease=Ease::Out){
        if(!active()){current=count=0;elapsed=0;atStart=value;}
        if(count>=Capacity)return false;
        stages[count++]={v,ms>0?ms:0,ease};
        return true;
    }
    void to(Value v,double ms,Ease ease=Ease::Out){
        cancel();
        if(ms>0&&value!=v)append(v,ms,ease);
        else set(v);
    }
    bool advance(double delta){
        if(!active()||!(delta>=0))return false;
        while(active()){
            const auto &s=stages[current];
            if(delta>=s.ms-elapsed){
                delta-=s.ms-elapsed;
                value=atStart=s.target;
                ++current;elapsed=0;
                continue;
            }
            elapsed+=delta;
            for(unsigned i=0;i<N;i++)value[i]=sample(atStart[i],s.target[i],elapsed/s.ms,s.easing);
            break;
        }
        if(!active())cancel();
        return true;
    }
    float get()const{return value[0];}
};
inline Track<3>::Value rgb(unsigned color){
    return {{float(color>>16&255),float(color>>8&255),float(color&255)}};
}
inline unsigned rgb(const Track<3>::Value &v){
    unsigned result=0;
    for(float n:v)result=(result<<8)|unsigned(std::max(0.f,std::min(255.f,n))+.5f);
    return result;
}

struct Meter {
    int target=0;
    Track<1> shown,loss,accent;
    bool recovering=false;
    void reset(int n){
        target=n;
        shown.set({float(n)});
        loss.set({float(n)});
        accent.set({0});
        recovering=false;
    }
    void update(int n,double ms,bool reduced,bool boss=false){
        if(reduced){reset(n);return;}
        // Advance the running transition first. An interruption starts from
        // the value already reached on this frame, even after a long frame.
        shown.advance(ms);loss.advance(ms);accent.advance(ms);
        if(n==target)return;
        const bool damage=n<target;
        recovering=!damage;
        const float hit=float(n);
        if(damage){
            loss.set({std::max(float(target),std::max(loss.get(),shown.get()))});
            loss.append(loss.value,boss?250:125,Ease::Linear);
            loss.append({hit},boss?520:300,Ease::InOut);
        }else loss.set({hit});
        shown.to({hit},damage?(boss?220:160):260,Ease::Out);
        accent.set({1});
        accent.to({0},damage?260:405,Ease::Out);
        target=n;
    }
};
}
