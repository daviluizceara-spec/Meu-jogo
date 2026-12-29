#pragma once
#include "interface.h"
#include "ui_animation.h"

namespace UiPolish {
struct Dissolve {
    std::vector<unsigned> previous;
    UiAnim::Track<1> opacity;
    void begin(const unsigned *frame, bool reduced, int ms=155) {
        opacity.set({0});
        if(reduced)return;
        Interface::Kit::captureHalf(frame,previous);
        opacity.set({1});
        opacity.to({0},ms,UiAnim::Ease::InOut);
    }
    void cancel(){opacity.set({0});}
    bool active()const{return opacity.active();}
    void draw(unsigned *frame)const{
        unsigned a=unsigned(opacity.get()*256);
        if(!a)return;
        for(int y=0;y<height;++y){
            auto line=frame+y*width;
            auto cached=previous.data()+(y/2)*(width/2);
            for(int x=0;x<width;x+=2){
                line[x]=blend2(line[x],cached[x/2],a);
                line[x+1]=blend2(line[x+1],cached[x/2],a);
            }
        }
    }
};

inline void title(unsigned *frame,double seconds,bool reduced) {
    using namespace Interface;
    const auto &image=kit().background[0];
    if(reduced||seconds==0||image.empty()){kit().paintTitle(frame);return;}
    constexpr int step=Kit::backgroundStep, stride=width/step;
    const float pan=4*sinf(float(seconds)*.31f);
    const int fall=int(lround(2*sinf(float(seconds)*.23f)))/step;
    for(int y=0;y<height;++y){
        const int drift=int(lround(pan*(.38f+.62f*y/height)))/step;
        auto row=image.data()+std::max(0,std::min(height/step-1,y/step+fall))*stride;
        auto out=frame+y*width;
        if(step==1){
            int start=std::max(0,-drift),end=width-std::max(0,drift);
            std::fill_n(out,start,row[0]);
            memcpy(out+start,row+start+drift,(end-start)*sizeof(unsigned));
            std::fill(out+end,out+width,row[stride-1]);
        }else{
            for(int x=0;x<width;x+=2){
                int u=std::max(0,std::min(stride-1,x/2+drift));
                out[x]=out[x+1]=row[u];
            }
        }
    }
    Canvas ink{frame};
    for(int n=0;n<14;++n){
        float phase=fmodf(float(seconds)*(.064f+.003f*(n%5))+.173f*n,1.f);
        int x=1010+(217*n)%817+int(15*sinf(phase*6.28f+n));
        int y=850-int(514*phase)+(37*n)%69;
        int alpha=int(45*sinf(phase*3.14159f));
        ink.jewel(x,y,n%5==0?2:1,0xf2b29b,alpha);
    }
}
}
