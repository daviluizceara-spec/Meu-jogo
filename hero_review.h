#pragma once
#include "room.h"

namespace HeroAnimation {
struct Demo { const char *name; State expected; int ticks; };
constexpr Demo demos[]={
    {"Idle · respiração",Idle,300},{"Corrida",Run,117},{"Frenagem",Stop,99},
    {"Salto",Rise,139},{"Queda",Fall,106},{"Aterrissagem",Land,111},
    {"Dash",GroundDash,92},{"Esquiva · estudo visual",Dodge,99},
    {"Deslizamento na parede",WallSlide,128},{"Salto na parede",WallJump,108},
    {"Dano",Hurt,135},{"Cura",Heal,156},{"Interação",Interact,105},{"Derrota",Death,155},
};
constexpr Block reviewFloor[]={{-160,1000,3500,620,false}};
constexpr Block reviewWall[]={{-160,1000,3500,620,false},{1750,150,550,850,false}};

struct Review {
    Motion motion;
    Combat combat;
    Player animation;
    int item=0,tick=0;
    static constexpr int count=sizeof demos/sizeof *demos;
    Review(){restart();}
    void restart(){
        motion=Motion{};
        motion.x=1380; motion.y=1000;
        motion.terrain={1,reviewFloor};
        combat=Combat{};
        animation=Player{};
        tick=0;
        switch(demos[item].expected){
        case Stop:
            motion.vx=600;motion.stride=motion.sprint=1;
            break;
        case Fall: case Land:
            motion.grounded=false;
            motion.y=demos[item].expected==Fall?405:772;
            motion.vy=demos[item].expected==Fall?165:620;
            motion.air=1;
            break;
        case WallSlide: case WallJump:
            motion.terrain={2,reviewWall};
            motion.x=1750-Motion::half;
            motion.y=438;
            motion.vy=340;
            motion.air=1;
            motion.grounded=false;
            break;
        case Heal: --combat.life.hp; break;
        case Death: combat.life.hp=1; break;
        default: break;
        }
    }
    void select(int direction){
        item=(item+count+direction)%count;
        restart();
    }
    void step(){
        if(tick>=demos[item].ticks)restart();
        const State kind=demos[item].expected;
        if(kind==Dodge){
            motion.time=tick*dt;
            motion.dashPose=.37f*Motion::ease(tick/8.f)*Motion::ease((44-tick)/18.f);
            motion.surge=motion.dashPose;
            motion.x=1380+165*Motion::ease(tick/43.f);
            float tuck=Motion::ease(tick/8.f)*Motion::ease((38-tick)/18.f);
            motion.feet[0].lift=9*tuck;
            motion.feet[1].lift=6*tuck;
            motion.impact=tuck;
            animation.state=Dodge;
            animation.pose=clips[Dodge].sample(float(tick));
            ++tick;
            return;
        }
        Input in{};
        switch(kind){
        case Run: in.axis=1; break;
        case Stop: in.axis=tick<23?1.f:0.f; break;
        case Rise: in.axis=.54f; in.jump=tick<74; break;
        case Fall: in.axis=.19f;break;
        case GroundDash: in.axis=tick<36?1.f:0.f;in.dash=tick==10; break;
        case WallSlide: in.axis=1; break;
        case WallJump: in.axis=tick<15?1.f:-1.f;in.jump=tick>=15 && tick<66;break;
        case Heal: in.heal=tick>=16 && tick<112;break;
        case Hurt: case Death: in.hurt=tick==18;break;
        default: break;
        }
        combat.step(motion,in,Cut::None);
        animation.advance(motion,combat,in,kind==Interact && tick==24);
        ++tick;
    }
    void paint(Room &room,unsigned *dst)const{
        Motion view=motion;
        view.cam=0; view.camY=-257;
        Room::graybox(dst,view,0,-257);
        room.lua.hero(room.actor,{dst,0,-257,Room::zoom},view,combat,&animation,1.31f,0xffffff);
    }
    void draw(Room &room,unsigned *dst,bool pad)const {
        paint(room,dst);
        using namespace Interface;
        Canvas ui{dst};
        ui.rect(94,66,632,205,night,236);
        ui.text(Menu,129,131,"Visor de animações",ivory);
        ui.text(Label,129,188,demos[item].name,bright);
        char number[48];
        snprintf(number,sizeof number,"Clipe %d de %d",item+1,count);
        ui.text(Small,129,232,number,muted);
        ui.rect(94,943,1732,71,night,230);
        ui.text(Small,129,988,pad?"Esq. / dir. · clipe     L3 · repetir     Triângulo · pista     Touchpad · sair":
                                "Setas · clipe     R · repetir     F1 · pista     Esc · sair",muted);
    }
};
}
