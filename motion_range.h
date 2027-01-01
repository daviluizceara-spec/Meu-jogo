#pragma once
#include "room.h"

namespace MovementRange {
constexpr int wide=7800, high=2416;
constexpr Block course[]={
    {-96,0,96,2080,false},{wide,0,96,2080,false},{0,2080,wide,336,false},
    {0,1240,1820,840,false},{1000,1048,214,192,false},
    {2060,1352,1290,728,false},{2380,1144,460,32,true},{2660,784,400,232,false},
    {3660,1224,930,856,false},{3910,1040,248,184,false},
    {5025,1344,1025,736,false},{5350,1120,325,32,true},
    {6180,1504,310,32,true},
    {6500,1560,1300,520,false},{6760,1352,286,208,false},
};
struct Station {int x,y;const char *label,*hint;};
constexpr Station stations[]={
    {420,1240,"Arranque e frenagem","Inverta a direção no piso plano e passe sobre o bloco de 192 u."},
    {2220,1352,"Quina e plataforma","Salte perto das extremidades do teto e atravesse a plataforma por baixo."},
    {4280,1224,"Distância e queda","Cruze os vãos de 435 e 450 u. Compare toque e salto sustentado."},
    {6600,1560,"Desnível e aterrissagem","Retorne pelos degraus ou teste o salto após deixar a borda."},
};
struct Field {const char *label; int Locomotion::*value; int min,max,step;};
constexpr Field fields[]={
    {"Velocidade máxima",&Locomotion::speed,440,900,20},
    {"Aceleração no chão",&Locomotion::groundAccel,3000,14000,250},
    {"Freio no chão",&Locomotion::groundBrake,3200,15000,250},
    {"Reversão no chão",&Locomotion::groundTurn,4000,16000,250},
    {"Aceleração no ar",&Locomotion::airAccel,3500,13000,250},
    {"Freio no ar",&Locomotion::airBrake,2000,10000,250},
    {"Reversão no ar",&Locomotion::airTurn,4200,16000,250},
    {"Impulso do salto",&Locomotion::jumpSpeed,1000,1480,20},
    {"Corte ao soltar",&Locomotion::jumpCut,330,820,15},
    {"Gravidade na subida",&Locomotion::gravityUp,1900,3800,50},
    {"Gravidade na queda",&Locomotion::gravityDown,2000,5000,50},
    {"Limite de queda",&Locomotion::fallSpeed,900,2200,25},
    {"Coyote time (ticks)",&Locomotion::coyote,0,22,1},
    {"Buffer do salto (ticks)",&Locomotion::jumpBuffer,1,26,1},
    {"Correção de quina",&Locomotion::corner,0,42,2},
    {"Antecipação da câmera",&Locomotion::cameraLead,0,375,12},
    {"Acompanhamento da câmera",&Locomotion::cameraFollow,5,30,1},
    {"Câmera na queda",&Locomotion::cameraDrop,5,35,1},
};
struct Trial {
    Motion motion;
    Tuning tune;
    Combat poseContext;
    HeroAnimation::Player pose;
    int station=0,row=0;
    bool tuning=false,releaseJump=true;
    static constexpr int count=sizeof stations/sizeof *stations;
    static constexpr int options=sizeof fields/sizeof *fields;
    void reset(){
        motion=Motion{};
        motion.powers=0;
        motion.terrain={sizeof course/sizeof *course,course};
        motion.mapW=wide; motion.mapH=high;
        motion.x=stations[station].x; motion.y=stations[station].y;
        motion.followMap(true,tune.movement);
        pose={};
        releaseJump=true;
    }
    void choose(int dy,int dx){
        row=(row+options+dy)%options;
        if(!dx)return;
        const auto &f=fields[row];
        auto &value=tune.movement.*f.value;
        value=int(limit(value+dx*f.step,f.min,f.max));
    }
    void step(Input in){
        if(tuning)return;
        if(releaseJump){
            releaseJump=in.jump;
            in.jump=in.tap=false;
        }
        in.hurt=in.heal=false;
        motion.step(in,tune);
        pose.advance(motion,poseContext,in,false);
        if(motion.y>=course[2].y) reset();
    }
    void draw(Room &room,unsigned *dst,bool pad)const {
        using namespace Interface;
        Room::graybox(dst,motion,int(motion.cam+.5f),int(motion.camY+.5f));
        room.lua.hero(room.actor,{dst,int(motion.cam+.5f),int(motion.camY+.5f),Room::zoom},motion,poseContext,
                      &pose,Attacks::visualScale(Ruins::Spring),ivory);
        Canvas ui{dst};
        ui.rect(76,56,930,202,night,236);
        ui.text(Menu,110,117,"Pista de movimento",ivory);
        ui.text(Label,111,170,stations[station].label,bright);
        ui.text(Small,110,224,stations[station].hint,muted);
        char values[116];
        snprintf(values,sizeof values,"VX  %+.0f     VY  %+.0f     Saltos  %d     %s",
                 motion.vx,motion.vy,motion.launches,motion.grounded?"Chão":"Ar");
        ui.rect(76,906,1768,111,night,230);
        ui.text(Small,110,948,values,ivory);
        ui.text(Small,110,990,pad?"Direcional / analógico · mover     Cruz · saltar     R3 · trecho     R2 · ajustes     L1 · combate     Triângulo · animações     Touchpad · sair":
                                 "A/D ou setas · mover     Espaço · saltar     F4 · trecho     Tab · ajustes     F2 · combate     F1 · animações     Esc · sair",muted);
        if(!tuning)return;
        ui.rect(1080,111,740,753,night,247);
        ui.text(Menu,1125,175,"Ajustes da pista",ivory);
        ui.text(Small,1127,222,"Alterações valem nesta sessão da pista.",muted);
        int first=int(limit(row-3,0,options-7));
        for(int i=first;i<first+7;++i){
            int y=294+(i-first)*68;
            unsigned color=i==row?bright:muted;
            if(i==row)ui.stamp(Pointer,1117,y-13);
            ui.text(Label,1153,y,fields[i].label,color);
            char number[12];
            snprintf(number,sizeof number,"%d",tune.movement.*fields[i].value);
            ui.text(Label,1773,y,number,color,1);
        }
        ui.text(Small,1127,819,pad?"Direcional · ajustar     L3 · restaurar     R2 · voltar":
                                   "Setas · ajustar     R · restaurar     Tab · voltar",muted);
    }
};
}
