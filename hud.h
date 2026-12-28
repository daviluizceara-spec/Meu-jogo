#pragma once
#include "ink.h"

struct Hud {
    bool load(){return Interface::kit().load();}
    void draw(Ink ink,const Vitality &v,bool=false,const Motion * = nullptr,bool gamepad=false) {
        using namespace Interface;
        Canvas ui{ink.buf};
        ui.icon(Crest,96,60);
        for(int i=0;i<trav_ui::hpCount(v.maximum);i++){
            auto r=trav_ui::hpSlot(i);
            float hurt=i==v.hp?v.wound/46.f:0, heal=i==v.hp-1?v.bloom/54.f:0;
            int offset=int(3*(sinf(pi*hurt)-sinf(pi*heal)));
            ui.icon(Feather,r.x,r.y+offset,false,false,256,int(256*trav_ui::slotFill(v.shownHP,i)));
        }
        for(int i=0;i<v.capacity;i++){
            auto r=trav_ui::lumeSlot(i);
            int dy=v.channel && i>=v.energy-v.cost && i<v.energy ? int(3*sinf(v.channel*.18f)):0;
            ui.icon(Drop,r.x,r.y+dy,false,false,256,int(256*trav_ui::slotFill(v.shownEnergy,i)));
        }
        if(v.channel) ui.rect(188,176,166*v.channel/v.healTicks(),3,0x62d8cb);
        if(!v.alive() && v.fallen>24){
            int a=int(255*Motion::ease((v.fallen-24)/50.f));
            ui.rect(0,0,width,height,night,a*188/255);
            ui.center(Small,430,"JORNADA INTERROMPIDA",bronze,a);
            ui.center(Heading,517,"O silêncio permanece",ivory,a);
            ui.rule(696,550,528,a);
            if(v.fallen>62)ui.hint(960,642,gamepad?"Cruz":"Enter","Retornar ao descanso");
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
