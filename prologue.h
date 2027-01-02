#pragma once
#include "region.h"

namespace Prologue {
constexpr const char *wall="prologo.parede_aberta", *pot="prologo.vaso_quebrado",
                     *alcove="prologo.alcova", *cache="prologo.bolsa",
                     *inscription="prologo.relevo", *seen="prologo.reveal_seen";
constexpr int viewW=2400, viewH=1350;
enum Lesson { Move, Jump, Attack, Dodge, Rest, Count };
constexpr const char *learned[]={ "prologo.dica.mover", "prologo.dica.saltar",
    "prologo.dica.atacar", "prologo.dica.esquivar", "prologo.dica.descansar" };
struct State {
    unsigned acted=0;
    int idle=0, hint=-1, opacity=0, reveal=-1, retreat=0, breakAge=0;
    float camera=0;
    float originX=0, originY=0;
    int eventAge[3]={-1,-1,-1};
    bool reoffer=false;
    void enter(float x,float y){
        *this={};
        originX=x;originY=y;
    }
    void complete(Lesson id){acted|=1u<<id;}
    bool knows(Lesson id,const Ruins::WorldEvents &events)const{
        return (acted&(1u<<id)) || (!reoffer && events.count(learned[id]));
    }
    int stepHint(int next){
        if(next==hint)opacity=std::min(22,opacity+1);
        else if(opacity>0)--opacity;
        else hint=next;
        return hint;
    }
};
}
