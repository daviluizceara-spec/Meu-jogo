#pragma once
#include "audio_score.h"
#include <algorithm>
#include <cstdlib>

namespace Audio {
enum Bus { Music, Ambience, CombatFx, Movement, Dialogue, Cinematic, Ui, Buses };
enum Clip {
    Cave, Water, Wind, Embers, Limestone, Shale, Wood, Land, Slash, Hit, Stone,
    Flying, Rest, Ferry, Winch, Pickup, Cloth, Drip, Clips
};
struct Wave {
    PcmFrame *pcm=nullptr;
    int frames=0, rate=0, lap=0;
    ~Wave(){free(pcm);}

    bool read(const char *name) {
        char path[184];
#ifdef PS4
        snprintf(path,sizeof path,"/app0/%s",name);
#else
        snprintf(path,sizeof path,"%s",name);
#endif
        Data in(path);
        unsigned char h[44];
        if (!in.read(h,sizeof h) || memcmp(h,"RIFF",4) || memcmp(h+8,"WAVEfmt ",8) ||
            memcmp(h+36,"data",4) || h[20]!=1 || h[21]!=0 || h[22]!=2 ||
            h[23]!=0 || h[32]!=4 || h[34]!=16)
            return false;
        unsigned bytes, hz;
        memcpy(&bytes,h+40,4);
        memcpy(&hz,h+24,4);
        if ((hz!=sampleRate && hz!=bedRate) || bytes<sizeof(PcmFrame) ||
            bytes>sampleRate*4*50 || bytes%sizeof(PcmFrame))
            return false;
        auto samples=static_cast<PcmFrame *>(malloc(bytes));
        if(!samples)
            return false;
        if(!in.read(samples,bytes)){
            free(samples);
            return false;
        }
        free(pcm);
        pcm=samples;
        frames=int(bytes/sizeof(PcmFrame));
        rate=int(hz);
        return true;
    }
    void splice(int length) {
        lap=std::min(rate*length/1000,frames/3);
        for(int i=0;i<lap;++i){
            auto &b=pcm[frames-lap+i];
            float t=float(i+1)/lap;
            b={int16_t(mix(b.l,pcm[i].l,t)),int16_t(mix(b.r,pcm[i].r,t))};
        }
    }
};
struct Acoustics {
    float wet, decay, damping;
};
struct Config {
    float buses[Buses]={.86f,.95f,1,.87f,1,1,.78f};
    // Mineral, shale, roots, echoes and ceremonial stone.
    Acoustics rooms[5]={{.16f,.52f,.27f},{.21f,.57f,.17f},{.06f,.38f,.32f},
                        {.25f,.61f,.23f},{.26f,.67f,.20f}};
    struct Zone { int room; float x,y,w,h; Acoustics sound; };
    Zone zones[16]={{0,1320,2010,1830,850,{.26f,.62f,.17f}}};
    int count=1;
    int priority[Buses]={0,1,5,2,8,0,4};
    bool read(const char *file) {
        auto *in=SDL_RWFromFile(file,"rb");
        if(!in)
            return false;
        auto bytes=SDL_RWsize(in);
        char input[8193]{};
        bool ok=bytes>=0 && bytes<sizeof input && SDL_RWread(in,input,1,size_t(bytes))==size_t(bytes);
        SDL_RWclose(in);
        if(!ok)
            return false;
        Config next=*this;
        constexpr const char *names[]={"musica","ambiente","combate","movimento","dialogo","cinema","interface"};
        for(char *line=input; line && *line;){
            char *end=strchr(line,'\n');
            if(end)
                *end++=0;
            char kind[24]{}, name[24]{};
            if(sscanf(line,"%23s",kind)==1 && kind[0]!='#'){
                float a,b,c,d,x,y,w,h;
                int id,p;
                if(!strcmp(kind,"barramento") || !strcmp(kind,"prioridade")){
                    if(sscanf(line,"%*s %23s %f",name,&a)!=2 || !isfinite(a))
                        return false;
                    for(id=0;id<Buses && strcmp(name,names[id]);++id){}
                    if(id==Buses)
                        return false;
                    if(kind[0]=='b')
                        next.buses[id]=limit(a,0,1.35f);
                    else{
                        p=int(limit(a,0,14));
                        next.priority[id]=p;
                    }
                }else if(!strcmp(kind,"bioma")){
                    if(sscanf(line,"%*s %d %f %f %f",&id,&a,&b,&c)!=4 || id<0 || id>=5 ||
                       !isfinite(a) || !isfinite(b) || !isfinite(c))
                        return false;
                    next.rooms[id]={limit(a,0,.45f),limit(b,0,.77f),limit(c,.04f,.92f)};
                }else if(!strcmp(kind,"zona")){
                    if(sscanf(line,"%*s %d %f %f %f %f %f %f %f",&id,&x,&y,&w,&h,&a,&b,&d)!=8 ||
                       id<0 || id>=10 || !isfinite(x) || !isfinite(y) || !isfinite(w) || !isfinite(h) ||
                       !isfinite(a) || !isfinite(b) || !isfinite(d) || w<=0 || h<=0 || next.count>=16)
                        return false;
                    next.zones[next.count++]={id,x,y,w,h,{limit(a,0,.45f),limit(b,0,.77f),limit(d,.04f,.92f)}};
                }else
                    return false;
            }
            line=end;
        }
        *this=next;
        return true;
    }
    Acoustics zone(int biome, int room, float x, float y) const {
        auto space=rooms[biome];
        for(int i=0;i<count;++i){
            auto &a=zones[i];
            if(a.room!=room)
                continue;
            float edge=std::min(std::min(x-a.x,a.x+a.w-x),std::min(y-a.y,a.y+a.h-y));
            float t=Motion::ease(edge/220.f);
            space={mix(space.wet,a.sound.wet,t),mix(space.decay,a.sound.decay,t),mix(space.damping,a.sound.damping,t)};
        }
        return space;
    }
};
struct Spatial {
    Stereo gain;
    float tone;
};
inline Spatial pan(float dx,float dy,float reach,bool occluded) {
    float distance=sqrtf(dx*dx+dy*dy);
    float gain=Motion::ease(1-distance/reach);
    float side=limit(dx/710.f,-.88f,.88f);
    if(occluded)
        gain*=.43f;
    return {{gain*sqrtf(1-side),gain*sqrtf(1+side)},occluded?.23f:1.f};
}
struct Reverb {
    Stereo echo[4096]{}, colour{};
    unsigned cursor=0;
    Acoustics current{0,.40f,.31f}, target=current;
    Stereo apply(Stereo signal) {
        current.wet+=.00007f*(target.wet-current.wet);
        current.decay+=.00007f*(target.decay-current.decay);
        current.damping+=.00007f*(target.damping-current.damping);
        const auto early=echo[(cursor-913)&4095], late=echo[(cursor-3167)&4095];
        colour.left+=(late.right-colour.left)*current.damping;
        colour.right+=(late.left-colour.right)*current.damping;
        echo[cursor++&4095]=signal+colour*current.decay;
        return (early*.49f+colour*.51f)*current.wet;
    }
};
struct Mixer {
    struct Voice {
        Bus bus=Ui;
        int key=0, rank=0, frame=0, end=0, advance=0, fraction=0, life=0;
        const Wave *stereo=nullptr;
        const int16_t *mono=nullptr;
        Stereo gain{}, filtered{};
        float tone=1;
        bool active() const {return frame<end;}
    };
    static constexpr int maxVoices=18;
    Voice voices[maxVoices]{};
    unsigned started[Buses]{}, replaced=0, rejected=0, seed=471;
    int cap=maxVoices;
    Stereo steal[Buses]{};
    float gain[Buses]={1,1,1,1,1,1,1};
    float target[Buses]={1,1,1,1,1,1,1};
    float master=1, masterTarget=1;
    Reverb room;
    float random(){
        seed=seed*1664525u+1013904223u;
        return float(seed>>16)/65535.f;
    }
    void add(Voice cue) {
        if(cue.end<=0 || cue.gain.left+cue.gain.right<.001f)
            return;
        int free=-1, weakest=-1, repeated=0, first=-1;
        for(int i=0;i<cap;++i){
            auto &v=voices[i];
            if(!v.active()){
                if(free<0)
                    free=i;
                continue;
            }
            if(v.bus==cue.bus && v.key==cue.key){
                ++repeated;
                if(first<0 || voices[first].life<v.life)
                    first=i;
            }
            if(weakest<0 || v.rank<voices[weakest].rank ||
               (v.rank==voices[weakest].rank && v.life>voices[weakest].life))
                weakest=i;
        }
        int slot=repeated>=2?first:free>=0?free:weakest;
        if(slot<0 || (voices[slot].active() &&
                     (voices[slot].rank>cue.rank || (voices[slot].life<800 && repeated>=2)))){
            ++rejected;
            return;
        }
        auto &v=voices[slot];
        if(v.active()){
            steal[v.bus]=steal[v.bus]+Stereo{v.filtered.left*v.gain.left,v.filtered.right*v.gain.right};
            ++replaced;
        }
        ++started[cue.bus];
        v=cue;
    }
    void play(const Wave &wave,int key,Bus bus,int priority,Spatial p,float boost,float pitch=1,int ms=0){
        if(!wave.pcm)
            return;
        int end=ms?std::min(wave.frames,ms*wave.rate/1000):wave.frames;
        add({bus,key,priority,0,end,int(256*pitch*wave.rate/sampleRate),0,0,
             &wave,nullptr,p.gain*boost,{},p.tone});
    }
    void play(const int16_t *mono,int end,int key,Bus bus,int priority,Spatial p,float boost,int pitch){
        add({bus,key,priority,0,end,pitch,0,0,nullptr,mono,p.gain*boost,{},p.tone});
    }
    Stereo voicesSample(Stereo (&bus)[Buses]) {
        bool dialogue=false;
        for(int i=0;i<cap;++i){
            auto &v=voices[i];
            if(!v.active())
                continue;
            Stereo sample;
            int next=std::min(v.frame+1,v.end-1);
            float f=v.fraction*(1.f/256);
            if(v.stereo){
                const auto &p=v.stereo->pcm[v.frame], &n=v.stereo->pcm[next];
                sample={mix(p.l,n.l,f),mix(p.r,n.r,f)};
            }else{
                float mono=mix(v.mono[v.frame],v.mono[next],f);
                sample={mono,mono};
            }
            v.filtered=v.filtered+(sample+v.filtered*(-1))*v.tone;
            const float edge=std::min(limit(v.life/112.f,0,1),limit((v.end-v.frame)/500.f,0,1));
            bus[v.bus]=bus[v.bus]+Stereo{v.filtered.left*v.gain.left,v.filtered.right*v.gain.right}*edge;
            v.fraction+=v.advance;
            v.frame+=v.fraction>>8;
            v.fraction&=255;
            ++v.life;
            dialogue|=v.bus==Dialogue;
        }
        for(int i=0;i<Buses;++i)
            if(fabsf(steal[i].left)+fabsf(steal[i].right)>.1f){
                bus[i]=bus[i]+steal[i];
                steal[i]=steal[i]*.988f;
            }
        duck+= (dialogue?.54f-duck:1.f-duck)*(dialogue?.0014f:.00013f);
        Stereo mixdown, send;
        for(int i=0;i<Buses;++i){
            auto sample=bus[i]*gain[i];
            if(i==Music || i==Ambience)
                sample=sample*duck;
            mixdown=mixdown+sample;
            if(i==CombatFx || i==Movement || i==Ambience)
                send=send+sample*(i==Ambience?.21f:.65f);
        }
        return mixdown+room.apply(send);
    }
    float duck=1;
    void smooth() {
        master=approach(master,masterTarget,1.f/384);
        for(int i=0;i<Buses;++i)
            gain[i]=approach(gain[i],target[i],1.f/384);
    }
    static int16_t peak(float value) {
        // Soft knee with headroom for inter-sample peaks.
        float over=fabsf(value)-24100;
        return int16_t(over<=0?value:copysignf(24100+4700*over/(4700+over),value));
    }
};
}
