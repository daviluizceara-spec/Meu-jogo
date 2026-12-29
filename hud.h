#pragma once
#include "ink.h"
#include "ui_animation.h"

struct Hud {
    UiAnim::Meter life;
    UiAnim::Track<1> energy, lumeAccent;
    int changedLume=-1;
    bool lumeGained=false;
    int lastEnergy=-1;
    bool ready=false,reduced=false;
    double lowTime=0;
    void update(const Vitality &v,double ms,bool restart,bool lessMotion){
        reduced=lessMotion;
        if(restart||!ready){
            life.reset(v.hp);
            energy.set({float(v.energy)});
            lumeAccent.set({0});
            changedLume=-1;
            lastEnergy=v.energy;
            ready=true;
            lowTime=0;
        }
        life.update(v.hp,ms,reduced);
        if(reduced){
            energy.set({float(v.energy)});
            lumeAccent.set({0});
        }else{
            energy.advance(ms);
            lumeAccent.advance(ms);
            if(lastEnergy!=v.energy){
                lumeGained=v.energy>lastEnergy;
                changedLume=lumeGained?v.energy-1:v.energy;
                energy.to({float(v.energy)},lumeGained?235:165,UiAnim::Ease::InOut);
                lumeAccent.set({1});
                lumeAccent.to({0},320);
            }
        }
        lowTime=(!reduced&&v.hp==1)?fmod(lowTime+ms,1440.0):0;
        lastEnergy=v.energy;
    }
    bool load(){return Interface::kit().load();}
    void draw(Ink ink,const Vitality &v,bool=false,const Motion * = nullptr,bool gamepad=false) {
        using namespace Interface;
        Canvas ui{ink.buf};
        ui.inBox(Medallion,UiV3::medal);
        ui.inBox(Portrait,UiV3::portrait);
        bool live=ready&&life.target==v.hp;
        float hp=live?life.shown.get():float(v.hp);
        float old=live&&!life.recovering?life.loss.get():hp;
        float charge=lastEnergy==v.energy?energy.get():float(v.energy);
        float critical=v.hp==1&&!reduced
            ? UiAnim::reveal(std::min(lowTime,1440-lowTime),720,UiAnim::Ease::InOut):0;
        const auto &hpBox=UiV3::health;
        for(int i=0;i<v.maximum;i++){
            int box[]={hpBox[0]+i*hpBox[4],hpBox[1],hpBox[2],hpBox[3]};
            const float fill=trav_ui::slotFill(hp,i);
            const float ghost=std::max(0.f,trav_ui::slotFill(old,i)-fill);
            float pulse=0;
            if(live&&i==(life.recovering?v.hp-1:v.hp))pulse=life.accent.get();
            if(i==0&&critical>0)pulse=std::max(pulse,critical*.46f);
            unsigned color=live&&life.recovering?0x9ff3dd:v.hp==1?0xf37c77:0xffb385;
            int lift=!reduced&&live&&life.recovering?-int(3*pulse):0;
            box[1]+=lift;
            ui.inBox(EmptyFeather,box);
            if(ghost>0)ui.inBox(Feather,box,int(115*ghost));
            if(fill>0){
                auto &art=kit().art[Feather];
                ui.icon(Feather,box[0]+(box[2]-art.w)/2,box[1]+(box[3]-art.h)/2,
                        false,false,int(255*fill),256,0,color,int(112*pulse));
            }
        }
        ui.rect(240,148,std::max(170,v.maximum*hpBox[4]),1,seam,210);
        const auto &lumeBox=UiV3::lume;
        for(int i=0;i<v.reserve;i++){
            int dy=!reduced&&v.channel&&i>=v.energy-v.cost&&i<v.energy?int(3*sinf(v.channel*.18f)):0;
            int box[]={lumeBox[0]+i*lumeBox[4]+(i/2)*lumeBox[5],lumeBox[1]+dy,lumeBox[2],lumeBox[3]};
            ui.inBox(EmptyLume,box);
            const float fill=trav_ui::slotFill(charge,i);
            const float pulse=i==changedLume?lumeAccent.get():0;
            if(lumeGained)box[1]-=int(3*pulse);
            if(!lumeGained && pulse>0)ui.inBox(Drop,box,int(96*pulse));
            auto &drop=kit().art[Drop];
            ui.icon(Drop,box[0]+(box[2]-drop.w)/2,box[1]+(box[3]-drop.h)/2,false,false,
                    int(255*fill),256,0,0xd6e8ff,int(lumeGained?106*pulse:0));
        }
        if(v.channel)ui.rect(246,209,235*v.channel/v.healTicks(),2,aqua);
        if(!v.alive() && v.fallen>24){
            int a=reduced?255:int(255*UiAnim::reveal(v.fallen-24,50));
            ui.rect(0,0,width,height,night,a*216/255);
            ui.stamp(Crest,960,329,a);
            ui.center(Heading,468,"O silêncio permanece",ivory,a);
            ui.stamp(Filigree,960,546,a);
            if(v.fallen>62){
                ui.focus(960,672,220,a);
                ui.center(Body,685,"Retornar ao descanso",bright,a);
                ui.center(Small,755,gamepad?"Cruz · Confirmar":"Enter · Confirmar",muted,a);
            }
        }
    }
    // Two spirals of petals converge at the brooch, then lift as the mask rises.
    static void petals(Ink &ink, const Motion &m, const Vitality &v) {
        if (!v.channel && !v.bloom)
            return;
        float t = v.channel ? v.channel / float(v.healTicks()) : 1 - v.bloom / 54.f;
        int x = int(m.x) - ink.cx, y = int(m.y) - ink.cy;
        float a = v.channel ? Motion::ease(t * 4) : 1 - Motion::ease(t);
        float light = a * (v.channel ? t : 1);
        int center = y - 144;
        for (int i = 6; i > 0; i--)
            ink.disc(x, center, 24 * i, 0x42ebce, int(light * 17));
        if (v.bloom) {
            float r = Motion::ease(t);
            ink.disc(x, center, int(52 + 172 * r), 0x91fff0, int(a * 209), 3);
            ink.diamond(x, center, 12, int(200 * a), 0xe7ffff, int(201 * a));
            ink.diamond(x, center, int(152 * a), 6, 0xffefbf, int(234 * a));
        }
        for (int j = 0; j < 28; j++) {
            float p = v.channel ? fmodf(t * 1.6f + j * .137f, 1.f) : t;
            float angle = j * 2.4f + t * 5;
            float r = v.channel ? (138 - 120 * p) : 36 + 151 * Motion::ease(p);
            int u = x + int(cosf(angle) * r);
            int w = v.channel ? y - 7 - int(p * 142 + 31 * sinf(angle))
                              : center + int(sinf(angle) * r * .8f - 167 * p);
            int opacity = int(251 * a * (v.channel ? sinf(pi * p) : 1));
            ink.diamond(u, w, 3 + j % 3, 6 + j % 7, j % 3 ? 0x78fff0 : 0xffdc94, opacity);
            ink.diamond(u, w, 2, 5, 0xfffcdc, opacity);
        }
        for (int i = 0; i < 78; i++) {
            float phase = pi * 2 * i / 78;
            int u = x + int((126 - 55 * t) * cosf(phase));
            int w = y - 4 + int(15 * sinf(phase));
            ink.diamond(u, w, 4, 2, 0xb2ffe9, int(a * 180));
        }
    }
};
