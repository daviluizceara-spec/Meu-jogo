#pragma once
#include "fauna.h"
#include "combat_range.h"
#include "sound.h"

namespace Fauna {
struct Pack {
    using Atlas=CombatFeedback::Atlas;
    Atlas::Image images[ImageCount];
    std::vector<int16_t> samples[SoundCount];
    bool ready=false;

    bool load() {
        if(ready) return true;
#ifdef PS4
        Data art("/app0/assets/fauna-art.bin"), audio("/app0/assets/fauna-sfx.bin");
#else
        Data art("assets/fauna-art.bin"), audio("assets/fauna-sfx.bin");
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
        return ready=art.remaining()==0 && audio.remaining()==0;
    }
    void stamp(Ink ink,int id,Point2 at,float scale,int face,int alpha=256,float angle=0) const {
        Atlas::paint(ink,images[id],at,scale,angle,face,alpha);
    }
    void listen(Sound &sound,const Motion &m,Field &field) const {
        if(!ready || !sound.ready) {field.cueCount=0;return;}
        sound.lock();
        for(int i=0;i<field.cueCount;++i) {
            const auto &event=field.cues[i];
            const auto &pcm=samples[event.clip];
            const auto where=sound.location(&m,event.at.x,event.at.y,1450);
            sound.mixer.play(pcm.data(),int(pcm.size()),370+event.clip,Audio::CombatFx,
                             sound.config.priority[Audio::CombatFx]+1,where,event.gain*sound.localVolume,256);
        }
        field.cueCount=0;
        sound.unlock();
    }
};

struct Trial {
    Motion motion;
    Combat combat;
    Field field;
    HeroAnimation::Player pose;
    bool advanced=true;
    void reset() {
        const auto settings=combat.lab;
        combat={};combat.lab=settings;
        combat.life.reset(settings.capacity);
        motion={};
        motion.powers=advanced?Abilities::moves:0;
        motion.terrain={sizeof course/sizeof *course,course};
        motion.mapW=3570;motion.mapH=1540;
        motion.x=452;motion.y=ground;
        motion.followMap(true,combat.lab.movement);
        field={};pose={};
    }
    void step(Input input,Cut cut) {
        combat.step(motion,input,cut,[](void *ctx,Combat &c,Motion &m,Blade b) {
            static_cast<Field *>(ctx)->tick(c,m,b);
        },&field);
        pose.advance(motion,combat,input,false);
    }
    void draw(Room &room,unsigned *dst,const Pack &pack,bool pad) const {
        Motion view=motion;
        if(combat.shakeLife) combat.shakeCamera(view,Room::zoom,room.reduceUi);
        if(combat.action.kind!=Cut::None) view.face=combat.action.direction;
        else if(combat.evading()) view.face=combat.dodgeFace;
        const int cx=int(floorf(view.cam+.5f)),cy=int(floorf(view.camY+.5f));
        const Ink ink{dst,cx,cy,Room::zoom};
        Room::graybox(dst,view,cx,cy);
        const int quality=room.vfx.cfg.quality;
        room.combatArt.draw(ink,view,combat,quality,room.lighting.cfg,true);
        for(const auto &e:field.enemies) {
            if(!Encounter::visible(view,e.x,e.y-96,285)) continue;
            int alpha=e.alive()?256:int(256-120*Motion::ease((e.age-duration(*e.profile().defeat))/60.f));
            pack.stamp(ink,e.frame(),{e.x,e.y},e.profile().pixelScale,e.face,alpha);
            if(quality && room.combatArt.ready && e.species==Junco && e.state==Recover && e.landed>0) {
                float u=1-e.landed/19.f;
                room.combatArt.stamp(ink,CombatFeedback::Sprite::dust_medium,{e.x,e.y},1.13f+.65f*u,0,
                                     e.face,int(115*(1-u)));
            }
            if(quality && room.combatArt.ready && e.stoneAge) {
                constexpr CombatFeedback::Sprite stone[]={CombatFeedback::Sprite::chip_01,CombatFeedback::Sprite::chip_03};
                const float u=1-e.stoneAge/20.f;
                for(int i=0;i<2;++i) {
                    const Point2 at{e.stoneContact.x+e.face*(1+i*27)*u,e.stoneContact.y-(18+i*27)*u+36*u*u};
                    room.combatArt.stamp(ink,stone[i],at,.84f,e.face*u*(i?-2.f:3.f),1,int(196*(1-u)));
                }
            }
            if(combat.lab.boxes && e.alive()) {
                Ink debug=ink;
                for(int i=0;i<3;++i) {
                    auto d=e.body(i);
                    debug.disc(int(d.center.x)-cx,int(d.center.y)-cy,int(d.radius),0x88e7cd,197,2);
                }
                if(e.active()) {
                    auto b=e.attack();
                    debug.line(int(b.grip.x)-cx,int(b.grip.y)-cy,int(b.tip.x)-cx,int(b.tip.y)-cy,0xff735f,216,3);
                }
            }
        }
        const auto &s=field.seed;
        if(s.life) {
            const float tilt=atan2f(s.velocity.y,s.velocity.x*s.face)*s.face;
            if(quality) pack.stamp(ink,seed_trail,s.at,.36f,s.face,156,tilt);
            pack.stamp(ink,Fauna::seed,s.at,.27f,s.face,256,tilt);
        }
        if(s.pollen && quality) {
            float age=1-s.pollen/31.f;
            pack.stamp(ink,pollen_burst,s.impact,.32f+.20f*age,1,int(200*(1-age)));
            if(quality>1) pack.stamp(ink,pollen_ring,s.impact,.30f+.45f*age,1,int(98*(1-age)));
        }
        Ink brush=ink;
        brush.spectral(view);
        brush.trail(combat);
        room.actor.draw(dst,view,combat.action,Room::zoom,1,0xffffff,&pose,motion.face);
        if(room.combatArt.ready && quality) room.combatArt.draw(ink,view,combat,quality,room.lighting.cfg,false);
        else {brush.effects(combat);brush.perfectStep(view,combat);}
        brush.recoil(view);
        brush.debug(view,combat);
        brush.zoom=1;
        brush.panel(combat.lab,combat.life);
        using namespace Interface;
        Canvas ui{dst};
        ui.rect(76,56,1055,161,night,230);
        ui.text(Menu,110,113,"Fauna da Nascente",ivory);
        const char *status=!combat.life.alive()?"Derrota · reinicie o encontro":
                           field.cleared==3?"Encontro concluído · reinicie para repetir":
                           "Casco de Vertente · Saltador de Junco · Esporídeo";
        ui.text(Label,110,169,status,bright);
        char life[100];
        snprintf(life,sizeof life,"Penas %d de %d   ·   Lume %d   ·   %s",combat.life.hp,combat.life.maximum,
                 combat.life.energy,advanced?"Técnicas de treino":"Início de campanha");
        ui.rect(76,892,1768,120,night,230);
        ui.text(Label,110,938,life,ivory);
        ui.text(Small,110,984,pad?
                "Quadrado · atacar   Círculo · esquivar   L3 · reiniciar   R3 · técnicas   Triângulo · ajustes   L1 · pista":
                "J · atacar   H · esquivar   R · reiniciar   F4 · técnicas   F1 · ajustes   F2 · pista",muted);
    }
};
}
