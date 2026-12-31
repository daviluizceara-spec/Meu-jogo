#pragma once
#include "motion_range.h"

namespace CombatRange {
constexpr const char *names[] = {
    "Primeiro corte", "Corte em corrida", "Corte aéreo", "Ascendente", "Descendente", "Corte baixo",
    "Segundo corte", "Terceiro corte", "Segundo corte aéreo", "Carregado", "Contra-ataque"
};
static_assert(sizeof names / sizeof *names == Attacks::Styles,"Each attack needs a training label");

struct Trial {
    Motion motion;
    Combat combat;
    HeroAnimation::Player pose;
    bool advanced = true;
    bool spent = false;
    int threat = 0;
    float from = 0, to = 0, edgeY = 0;
    static constexpr int release = 46, contact = 9;

    Trial() { reset(); }
    void reset() {
        const auto settings=combat.lab;
        motion = {};
        combat = {};
        combat.lab=settings;
        motion.powers = advanced ? Abilities::moves : 0;
        motion.terrain = {sizeof MovementRange::course / sizeof *MovementRange::course,MovementRange::course};
        motion.mapW = MovementRange::wide;
        motion.mapH = MovementRange::high;
        motion.x = 640;
        motion.y = MovementRange::course[3].y;
        motion.followMap(true,combat.lab.movement);
        const float y=motion.y;
        combat.targets[0]={motion.x+159,y-128};
        combat.targets[1]={motion.x-190,y-128};
        combat.targets[2]={motion.x+52,y-317};
        combat.targets[3]={motion.x+163,y-11};
        threat=0;
        pose={};
    }
    void step(Input input,Cut cut,bool call) {
        if (call && !threat && motion.grounded) {
            threat=1;
            spent=false;
            from=motion.x+motion.face*236;
            to=motion.x-motion.face*130;
            edgeY=motion.y-85;
        }
        const bool timeMoves = !combat.freeze;
        combat.step(motion,input,cut);
        if (threat && timeMoves) {
            const Blade sweep{{from,edgeY},{to,edgeY}};
            if (threat>=release && !spent && touches(sweep,motion,12) &&
                motion.clearLine(from,edgeY,motion.x,motion.y-85)) {
                spent=true;
                combat.defend(motion,from>to?-1:1);
            }
            if (++threat>=release+contact) threat=0;
        }
        pose.advance(motion,combat,input,false);
        if (motion.y>=MovementRange::course[2].y) reset();
    }
    void draw(Room &room,unsigned *dst,bool pad) const {
        Motion view=motion;
        if (combat.action.kind!=Cut::None) view.face=combat.action.direction;
        else if (combat.evading()) view.face=combat.dodgeFace;
        if (combat.shakeLife) combat.shakeCamera(view,Room::zoom,room.reduceUi);
        const int cx=int(floorf(view.cam+.5f)), cy=int(floorf(view.camY+.5f));
        Room::graybox(dst,view,cx,cy);
        Ink ink{dst,cx,cy,Room::zoom};
        for (const auto &target:combat.targets) ink.gong(target);
        if (threat) {
            const bool active=threat>=release;
            int alpha=active?226:65+3*threat;
            ink.line(int(from)-cx,int(edgeY)-cy,int(to)-cx,int(edgeY)-cy,
                     active?0xffdbb7:0xe68a68,alpha,active?4:1);
        }
        ink.trail(combat);
        const int quality=room.vfx.cfg.quality;
        room.combatArt.draw(ink,view,combat,quality,room.lighting.cfg,true);
        room.actor.draw(dst,view,combat.action,Room::zoom,Attacks::visualScale(view.site),0xffffff,&pose,motion.face);
        if (room.combatArt.ready && quality)
            room.combatArt.draw(ink,view,combat,quality,room.lighting.cfg,false);
        else {
            ink.effects(combat,false);
            ink.perfectStep(view,combat);
        }
        ink.debug(view,combat);
        ink.zoom=1;
        ink.panel(combat.lab,combat.life);
        using namespace Interface;
        Canvas ui{dst};
        ui.rect(76,56,1010,204,night,236);
        ui.text(Menu,110,119,"Pista de combate",ivory);
        const auto &cut=combat.action;
        const char *label=cut.kind!=Cut::None?names[cut.style()]:
                          combat.evading()?"Esquiva":combat.chargeTicks?"Preparando corte":"Em guarda";
        ui.text(Label,110,169,label,bright);
        char state[144];
        if (combat.riposte) snprintf(state,sizeof state,"Esquiva perfeita · pressione Ataque para revidar");
        else if (cut.kind!=Cut::None)
            snprintf(state,sizeof state,"%s · quadro %d/%d",cut.active()?"Janela de acerto":
                     cut.tick<cut.timing().first?"Preparação":"Recuperação",cut.tick,cut.duration());
        else if (combat.chargeTicks) snprintf(state,sizeof state,"%s",combat.chargeTicks>=Attacks::chargeHold?
                                            "Carga completa · solte para atacar":"Segure para carregar");
        else if (threat) snprintf(state,sizeof state,"Desvie quando o golpe do treino cruzar a marca.");
        else snprintf(state,sizeof state,"%s",advanced?"Habilidades de treino":"Habilidades de um novo jogo");
        ui.text(Small,110,222,state,muted);
        ui.rect(76,883,1768,130,night,230);
        ui.text(Small,110,929,pad?"Quadrado · atacar/segurar     Círculo · esquivar     Cruz · saltar     Cima · golpe de treino":"J · atacar/segurar     H · esquivar     Espaço · saltar     E · golpe de treino",ivory);
        ui.text(Small,110,977,pad?"L3 · reiniciar     R3 · progressão     R2 · colisões     Triângulo · ajustes     L1 · pista":"R · reiniciar     F4 · progressão     Tab · colisões     F1 · ajustes     F2 · pista",muted);
    }
};
}
