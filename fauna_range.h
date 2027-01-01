#pragma once
#include "fauna.h"
#include "combat_range.h"
#include "sound.h"

namespace Fauna {
inline void Pack::listen(Sound &sound,const Motion &m,Field &field) const {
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
        pack.draw(ink,view,field,room.combatArt,quality,combat.lab.boxes);
        Ink brush=ink;
        brush.spectral(view);
        brush.trail(combat);
        room.lua.hero(room.actor,ink,view,combat,&pose,1,0xffffff);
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
