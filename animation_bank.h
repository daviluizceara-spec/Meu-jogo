#pragma once
#include "combat_fx_art.h"

namespace AnimationBank {
template<unsigned Count> struct Bank {
    using Atlas=CombatFeedback::Atlas;
    std::vector<Atlas::Image> clips[Count];
    bool load(const char *path) {
        Data file(path);
        char magic[4];
        uint32_t count=0;
        if(!file.read(magic,4) || memcmp(magic,"ANI1",4) || !file.read(&count,4) || count!=Count)
            return false;
        std::vector<char> packed;
        for(auto &clip:clips){
            uint32_t frames=0;
            if(!file.read(&frames,4) || frames==0 || frames>64)return false;
            clip.resize(frames);
            for(auto &frame:clip)if(!Atlas::readImage(file,frame,packed,512))return false;
        }
        return !file.remaining();
    }
    size_t bytes() const {
        size_t bytes=0;
        for(auto &clip:clips)for(auto &f:clip)bytes+=f.pixels.size()*4;
        return bytes;
    }
    void paint(Ink ink,unsigned clip,float phase,Point2 position,float scale,int face,int opacity=256,
               float angle=0,unsigned tint=0xffffff)const{
        const auto &c=clips[clip];
        int idx=std::min(int(c.size())-1,int(limit(phase,0,1)*c.size()));
        Atlas::paint(ink,c[idx],position,scale,angle,face,opacity,tint);
    }
};
inline float loop(int tick,int period){return float(tick%period)/period;}
}
