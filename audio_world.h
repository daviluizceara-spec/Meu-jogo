#pragma once
#include "audio_mix.h"
#include "journey.h"

namespace Audio {
struct Environment {
    struct Profile { float cavern, breeze, fire, body, detail; Clip floor; };
    static int biome(int site) {
        constexpr int types[]={0,3,3,1,3,0,2,4,3,4};
        return types[Ruins::profileOf(site)];
    }
    static Profile climate(int type) {
        constexpr Profile profiles[]={
            {.48f,.07f,0,.94f,.80f,Limestone},
            {.59f,.78f,0,1.04f,.43f,Shale},
            {.17f,1.12f,0,.69f,1.06f,Wood},
            {.42f,.61f,.15f,.89f,.70f,Limestone},
            {.35f,.16f,.93f,1.11f,.53f,Limestone}
        };
        return profiles[type];
    }
    struct Bed {
        unsigned cursor=0;
        Stereo gain{}, target{};
        Stereo render(const Wave &wave) {
            if(!wave.pcm)
                return {};
            gain.left+=.000085f*(target.left-gain.left);
            gain.right+=.000085f*(target.right-gain.right);
            int sample=int(cursor>>1);
            if(sample>=wave.frames){
                cursor=unsigned(wave.lap)*2;
                sample=wave.lap;
            }
            if(gain.left+gain.right<.00005f)
                return {};
            ++cursor;
            const auto &p=wave.pcm[sample];
            auto n=sample+1<wave.frames?wave.pcm[sample+1]:wave.pcm[wave.lap];
            float f=(cursor&1)?0:.5f;
            return {mix(p.l,n.l,f)*gain.left,mix(p.r,n.r,f)*gain.right};
        }
    } beds[4];
    int site=-2;
    bool arena=false;
    float updateTime=-100, previousX=0, previousY=0;
    void update(const Motion &m, const Combat &c, const Journey &j, Score &score, Mixer &mix, const Config &cfg){
        bool changed=site!=m.site || arena!=m.sanctum || m.time<updateTime ||
                     fabsf(m.x-previousX)>248 || fabsf(m.y-previousY)>248;
        if(!changed && m.time-updateTime<.027f)
            return;
        site=m.site;
        arena=m.sanctum;
        updateTime=m.time;
        previousX=m.x;previousY=m.y;
        int type=biome(site);
        auto p=climate(type);
        auto position=[&](float sx,float sy,float reach) {
            return pan(sx-m.x,sy-(m.y-110),reach,!m.clearLine(m.x,m.y-110,sx,sy)).gain;
        };
        auto room=cfg.zone(type,site,m.x,m.y);
        if(site<0)
            room={.12f,.46f,.31f};
        const auto edge=j.edge(m);
        if(edge.site>=0 && edge.weight){
            auto next=climate(biome(edge.site));
            auto nextRoom=edge.point?cfg.zone(biome(edge.site),edge.site,edge.point->spawn,edge.point->elevation)
                                    :cfg.rooms[biome(edge.site)];
            float t=edge.weight/256.f;
            p.cavern=::mix(p.cavern,next.cavern,t);
            p.breeze=::mix(p.breeze,next.breeze,t);
            p.fire=::mix(p.fire,next.fire,t);
            p.body=::mix(p.body,next.body,t);
            p.detail=::mix(p.detail,next.detail,t);
            room={::mix(room.wet,nextRoom.wet,t),::mix(room.decay,nextRoom.decay,t),
                  ::mix(room.damping,nextRoom.damping,t)};
        }
        mix.room.target=room;
        float damp=j.crossing?1.f:1-.50f*limit(float(j.fade)/Journey::span,0,1);
        float amount=(site>=0||m.sanctum)?damp*limit(c.lab.volume*.01f,0,1):0;
        float intensity=0;
        if(m.sanctum)
            intensity=c.boss.state==Guardian::Arrival?.12f:
                      c.boss.state==Guardian::Fracture?.85f:
                      c.boss.state==Guardian::Fall?.26f:
                      c.boss.second?1:.52f;
        else if(c.foe.committed() || (c.pair && c.nacar.committed()))
            intensity=.28f;
        int track=site<0?int(Score::Silence):type;
        if(m.sanctum){
            if(c.boss.state==Guardian::Fall||c.boss.state==Guardian::Gone)track=Score::Silence;
            else if(c.boss.second||(c.boss.state==Guardian::Fracture&&c.boss.age>=Forgotten::phase_change3))
                track=Score::GuardianCorrupt;
            else if(c.boss.state!=Guardian::Arrival||c.boss.introAge()>=Forgotten::entry8)
                track=Score::Guardian;
            else track=Score::Silence;
        }
        score.set(track,intensity,p.body*amount,p.detail*amount);
        beds[Cave].target={p.cavern*.39f*amount,p.cavern*.39f*amount};
        beds[Wind].target={p.breeze*.47f*amount,p.breeze*.38f*amount};
        beds[Embers].target=position(m.sanctum?2030:m.mapW*.58f,m.sanctum?670:m.y-160,1750)*(p.fire*.68f*amount);
        beds[Water].target={};
        if(m.sanctum)
            beds[Water].target={.39f*amount,.42f*amount};
        else if(site==Ruins::Spring){
            auto &l=Ruins::level(site);
            auto source=[&](Ruins::Feature kind,int number,float volume,float reach) {
                if(auto a=l.find(kind,number)){
                    auto &water=beds[Water].target;
                    water=water+position(a->x,a->y-85,reach)*(volume*amount);
                }
            };
            source(Ruins::Hint,0,.79f,1340);
            source(Ruins::Exit,2,1.f,1320);
            source(Ruins::Balcony,0,.78f,870);
        }else if(site==Ruins::Canal){
            beds[Water].target=position(3220,2016,2550)*(.98f*amount)+position(5280,2432,1750)*(.69f*amount);
        }else if(site==Ruins::Garden)
            beds[Water].target=position(2560,2520,1180)*(.32f*amount);
    }
    static Clip surface(const Motion &m,float foot){
        using namespace Ruins;
        if(m.site<0 || m.sanctum)
            return Limestone;
        auto &l=level(m.site);
        for(auto kind:{Dock,Lift}){
            auto p=l.find(kind);
            if(p && fabsf(m.y-p->y)<1 && fabsf(foot-p->x)<174)
                return Wood;
        }
        if(m.site==Spring)
            return m.y>=1856?Shale:Limestone;
        if(m.site==Canal)
            return m.y>=1900?Shale:Limestone;
        if(m.site==Bridge){
            for(auto &block:m.layout())
                if(block.ledge && foot>=block.x && foot<=block.x+block.w && fabsf(m.y-block.y)<1)
                    return Wood;
        }
        return climate(biome(m.site)).floor;
    }
};
}
