#pragma once
#include "fauna.h"
#include "animation_bank.h"

struct Sound;

namespace Fauna {
struct Pack {
    using Atlas=CombatFeedback::Atlas;
    Atlas::Image images[ImageCount];
    AnimationBank::Bank<17> continuity;
    std::vector<int16_t> samples[SoundCount];
    bool ready=false;

    bool load() {
        if(ready) return true;
#ifdef PS4
        Data art("/app0/assets/lua-fauna.bin"), audio("/app0/assets/fauna-sfx.bin");
        const char *animation="/app0/assets/anim-enemies.bin";
#else
        Data art("assets/lua-fauna.bin"), audio("assets/fauna-sfx.bin");
        const char *animation="assets/anim-enemies.bin";
#endif
        auto header=[](Data &file,const char *tag,unsigned count) {
            char magic[4];
            uint32_t n=0;
            return file.read(magic,4) && !memcmp(magic,tag,4) && file.read(&n,4) && n==count;
        };
        if(!header(art,"F16V",ImageCount)||!header(audio,"F16A",SoundCount)) return false;
        std::vector<char> packed;
        for(auto &image:images) if(!Atlas::readImage(art,image,packed,512)) return false;
        for(auto &sample:samples) {
            uint32_t n=0;
            if(!audio.read(&n,4)||!n||n>48000||n*2>audio.remaining()) return false;
            sample.resize(n);
            if(!audio.read(sample.data(),n*2)) return false;
        }
        return ready=art.remaining()==0 && audio.remaining()==0 && continuity.load(animation);
    }
    void stamp(Ink ink,int id,Point2 at,float scale,int face,int alpha=256,float angle=0) const {
        Atlas::paint(ink,images[id],at,scale,angle,face,alpha);
    }
    void listen(Sound &sound,const Motion &m,Field &field) const;
    void draw(Ink ink,const Motion &view,const Field &field,const Atlas &effects,int quality,bool debugBoxes,const Atlas::Image *sentinel=nullptr)const{
        for(const auto &e:field) {
            if(!e.alive() && e.age>=duration(*e.profile().defeat)+60)continue;
            if(!Encounter::visible(view,e.x,e.y-96,285)) continue;
            int alpha=e.alive()?256:int(256-120*Motion::ease((e.age-duration(*e.profile().defeat))/60.f));
            const bool looping=e.state==Idle || e.state==Patrol || e.state==Approach;
            const bool gait=e.state==Patrol || e.state==Approach;
            const auto &profile=e.profile();
            const float size=(e.species==Sentinel && sentinel?sentinel[0].h:
                              images[profile.idle->frames[0].image].h*profile.pixelScale)/134.f;
            if(looping || e.state==Hurt || e.state==Defeated){
                const int index=looping?int(gait):e.state==Hurt?2:3;
                const int tick=gait?e.walkTime:e.age;
                const int span=duration(e.clip());
                const float phase=looping?AnimationBank::loop(tick,span):float(tick)/span;
                continuity.paint(ink,int(e.species)*4+index,phase,{e.x,e.y},size,
                                 e.species==Sentinel?-e.face:e.face,alpha);
            }else if(e.species==Sentinel){
                if(!sentinel)continue;
                if(e.state==Windup || e.state==Active || e.state==Recover){
                    const float offset=e.state==Windup?0:e.state==Active?78:95;
                    continuity.paint(ink,16,(offset+e.age)/173.f,{e.x,e.y},size,-e.face,alpha);
                }else Atlas::paint(ink,sentinel[e.frame()],{e.x,e.y},1,0,-e.face,alpha);
            }else stamp(ink,e.frame(),{e.x,e.y},profile.pixelScale,e.face,alpha);
            if(quality && effects.ready && e.species==Junco && e.state==Recover && e.landed>0) {
                float u=1-e.landed/19.f;
                effects.stamp(ink,CombatFeedback::Sprite::dust_medium,{e.x,e.y},1.13f+.65f*u,0,
                                     e.face,int(115*(1-u)));
            }
            if(quality && effects.ready && e.stoneAge) {
                constexpr CombatFeedback::Sprite stone[]={CombatFeedback::Sprite::chip_01,CombatFeedback::Sprite::chip_03};
                const float u=1-e.stoneAge/20.f;
                for(int i=0;i<2;++i) {
                    const Point2 at{e.stoneContact.x+e.face*(1+i*27)*u,e.stoneContact.y-(18+i*27)*u+36*u*u};
                    effects.stamp(ink,stone[i],at,.84f,e.face*u*(i?-2.f:3.f),1,int(196*(1-u)));
                }
            }
            if(debugBoxes && e.alive()) {
                Ink debug=ink;
                for(int i=0;i<3;++i) {
                    auto d=e.body(i);
                    debug.disc(int(d.center.x)-ink.cx,int(d.center.y)-ink.cy,int(d.radius),0x88e7cd,197,2);
                }
                if(e.active()) {
                    auto b=e.attack();
                    debug.line(int(b.grip.x)-ink.cx,int(b.grip.y)-ink.cy,int(b.tip.x)-ink.cx,int(b.tip.y)-ink.cy,0xff735f,216,3);
                }
            }
        }
        const auto &s=field.seed;
        if(s.life) {
            const float tilt=atan2f(s.velocity.y,s.velocity.x*s.face)*s.face;
            if(quality) stamp(ink,seed_trail,s.at,.36f,s.face,156,tilt);
            stamp(ink,Fauna::seed,s.at,.27f,s.face,256,tilt);
        }
        if(s.pollen && quality) {
            float age=1-s.pollen/31.f;
            stamp(ink,pollen_burst,s.impact,.32f+.20f*age,1,int(200*(1-age)));
            if(quality>1) stamp(ink,pollen_ring,s.impact,.30f+.45f*age,1,int(98*(1-age)));
        }
    }
};
}
