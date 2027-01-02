#pragma once
#include "prologue_data.h"
#include "lua_art.h"
#include "animation_bank.h"
#include "vivo_motion.h"

namespace Prologue {
struct Art {
    using Atlas=CombatFeedback::Atlas;
    Atlas::Image images[ArtCount];
    AnimationBank::Bank<8> continuity;

    bool load(){
#ifdef PS4
        Data file("/app0/assets/prologo.bin");
        const char *animated="/app0/assets/anim-fauna.bin";
#else
        Data file("assets/prologo.bin");
        const char *animated="assets/anim-fauna.bin";
#endif
        char tag[4];
        uint32_t count=0;
        if(!file.read(tag,4) || memcmp(tag,"PRO1",4) || !file.read(&count,4) || count!=ArtCount)return false;
        std::vector<char> packed;
        for(auto &art:images)if(!Atlas::readImage(file,art,packed,1152))return false;
        return !file.remaining() && continuity.load(animated);
    }
    void at(Ink ink,ArtId id,float x,float y,float h,int opacity=256,int face=1) const {
        const auto &art=images[id];
        Atlas::paint(ink,art,{x,y},h/art.h,0,face,opacity);
    }
    void background(Ink ink,const Motion &m,int room)const{
        const auto &a=images[compositions[room].background];
        constexpr int w=width*124/100,h=height*124/100;
        const float centerX=ink.cx+width/(2*ink.zoom),centerY=ink.cy+height/(2*ink.zoom);
        Lua::Art::rectImage({ink.buf,0,0,1},a,-int(limit(centerX/m.mapW,0.f,1.f)*(w-width)),
                            -int(limit(centerY/m.mapH,0.f,1.f)*(h-height)),w,h,256);
    }
    void scenery(Ink ink,const Motion &m,const Journey *j,int room,bool foreground,bool reduced)const{
        const auto &comp=compositions[room];
        const float depths[]={.14f,.38f,.65f,1.f,1.15f};
        const float center=ink.cx+width/(2*ink.zoom);
        const float relative=center-m.mapW*.5f;
        for(unsigned i=0;i<comp.count;++i){
            const auto &p=comp.props[i];
            if((p.layer==Foreground)!=foreground)continue;
            if(p.id==intro_terreno_barricada && j && j->journal.events.count(wall))continue;
            Ink layer=ink;
            // Supported scenery stays on terrain; only distant layers and edge foliage drift.
            if(p.layer==Far || (p.layer==Foreground && !reduced))
                layer.cx-=int((1-depths[p.layer])*relative*.15f);
            const int x=int(p.x-p.w*p.px), y=int(p.y-p.h*p.py);
            if(x+p.w<layer.cx || x>layer.cx+width/layer.zoom ||
               y+p.h<layer.cy || y>layer.cy+height/layer.zoom)continue;
            float sway[13]={};
            bool flex=!reduced && (p.id==intro_decor_cascata || p.id==intro_decor_vinhas_brancas ||
                                   p.id==intro_decor_bandeira || p.id==parallax_samambaia_frente);
            if(flex)for(int k=1;k<12;++k)
                sway[k]=sinf(m.time*(p.id==intro_decor_cascata?4.48f:1.3f)+k*.38f)*sinf(pi*k/12)*2.7f;
            int opacity=p.opacity;
            if(p.id==intro_decor_reflexos)opacity=reduced?125:int(173+24*sinf(m.time*4));
            Lua::Art::rectImage(layer,images[p.id],x,y,int(p.w+.5f),int(p.h+.5f),opacity,flex?sway:nullptr);
        }
        if(foreground)return;
        // A compact illustrated glow per lamp. The low preset retains the art lighting.
        int budget=reduced?1:4;
        for(const auto &light:lights)if(light.room==room && budget>0){
            const int x=int((light.x-ink.cx)*ink.zoom),y=int((light.y-ink.cy)*ink.zoom);
            const float limitPx=reduced?106.f:218.f;
            const int radius=int(fminf(limitPx,light.r*ink.zoom));
            if(x+radius<0 || x-radius>=width || y+radius<0 || y-radius>=height)continue;
            const int opacity=int(205*(light.intensity+light.flicker*sinf(m.time*2.1f+light.x)));
            Nascente::lightPool(ink,x,y,radius,radius,light.color|0xff000000,opacity);
            --budget;
        }
    }
    static float ease(float v){return Motion::ease(v);}
    static Point2 path(const Point2 (&p)[4],float t){
        const float u=1-t;
        return {u*u*u*p[0].x+3*u*u*t*p[1].x+3*u*t*t*p[2].x+t*t*t*p[3].x,
                u*u*u*p[0].y+3*u*u*t*p[1].y+3*u*t*t*p[2].y+t*t*t*p[3].y};
    }
    void life(Ink ink,const Motion &m,const Journey *j,const Interactive::Art &objects,int room,bool reduced)const{
        const int age=j?j->prologue.eventAge[0]:-1;
        const int second=j?j->prologue.eventAge[1]:-1;
        const auto broken=[&](const char *key){return j&&j->journal.events.count(key);};
        if(room==0){
            if(age>=24 || age<0)at(ink,intro_decor_flores_rocha,752,1088,17,180);
            if(age<0)continuity.paint(ink,0,fmodf(m.time/1.1f,1.f),{752,1088},46.f/68,1);
            else if(age<24)at(ink,intro_fauna_lagarto_alerta,752,1088,46);
            else if(age<114)continuity.paint(ink,1,AnimationBank::loop(age-24,32),
                                             {752-112*ease((age-24)/90.f),1088},46.f/68,-1);
            if(second>=0 && second<216)
                at(ink,intro_decor_luz,1216,1095,215,int(31*sinf(pi*second/216.f)));
            if(broken(wall))at(ink,intro_terreno_entulho,416,1088,35);
            if(broken(wall) && !broken(alcove))at(ink,agua_fx_lume,160,1040,24,211);
            const int n=reduced?5:12;
            for(int k=0;k<n;++k){
                const float p=fmodf(m.time/(4+k%5)+k*.173f,1);
                at(ink,agua_fx_lume,452+k*62+21*sinf(2*pi*p),434+360*p,
                   7+k%3,int(120*sinf(pi*p)));
            }
        }else if(room==1){
            if(!broken(pot))objects.paint(ink,Interactive::profiles[0].art,480,1216,.92f,0);
            else objects.paint(ink,Interactive::profiles[0].art+2,480,1216,.92f,0);
            if(!broken(cache))at(ink,agua_fx_lume,2608,1110,27,230);
            if(age>=19)at(ink,intro_terreno_entulho,1500,1216,28,200);
            if(age<0)continuity.paint(ink,2,fmodf(m.time,1.f),{1500,1216},88.f/68,1);
            else if(age<19)at(ink,intro_fauna_ave_prepara,1500,1216,88);
            else if(age<236){
                constexpr Point2 points[]={{1500,1216},{1610,1040},{1850,850},{2200,615}};
                const auto p=path(points,ease((age-19)/216.f));
                continuity.paint(ink,3,AnimationBank::loop(age-19,17),p,72.f/68,1);
            }
            if(second>=0 && second<336)for(int k=0;k<4;++k){
                const float u=limit((second-k*10)/306.f,0.f,1.f);
                at(ink,intro_fauna_petala,2470+39*u+13*sinf(u*6+k),1129-41*sinf(pi*u)+48*u,12,int(230*sinf(pi*u)));
            }
        }else{
            if(age<0)at(ink,intro_fauna_mariposa_fechada,608,1020,36);
            else if(age<384){
                constexpr Point2 points[]={{608,1020},{670,950},{720,980},{820,900}};
                const auto p=path(points,ease(age/384.f));
                continuity.paint(ink,4,AnimationBank::loop(age,14),{p.x,p.y+7*sinf(age*.084f)},
                                 36.f/68,1,int(256*(1-ease((age-322)/62.f))));
            }
            const int n=reduced?6:18;
            for(int k=0;k<n;++k){
                float u=travessia::vivo::waterPhase(m.time+k*1.4/n,1.f/1.4);
                at(ink,agua_fx_gota,1728+19*sinf(k*5.f),950+170*u,7,int(135*sinf(pi*u)));
            }
        }
        if(j && j->prologue.breakAge){
            const auto *p=Ruins::level(m.site).find(Ruins::PrologueBreakable);
            const float u=1-j->prologue.breakAge/32.f;
            if(p)for(int i=0;i<5;++i)
                objects.paint(ink,Interactive::profiles[0].art+3+i,p->x+(i-2)*43*u,
                              p->y-50-65*sinf(pi*u)+(i%2)*9,.45f,-2+u*i,false,int(256*(1-u)));
        }
    }
    void wake(Ink ink,const Motion &m,int frame)const{
        continuity.paint(ink,7,frame/11.f,{m.x,m.y},184.f/190,1);
    }
    static void overlay(unsigned *dst,const Journey &j,const Motion &m,bool pad,bool reduced){
        if(Ruins::prologueRoom(m.site)<0 || j.book.open() || j.fade || j.crossing)return;
        using namespace Interface;
        const auto &s=j.prologue;
        Canvas u{dst};
        if(m.time<4 && Ruins::prologueRoom(m.site)==0 && !s.knows(Move,j.journal.events))
            u.center(Small,127,"Encontre a passagem para a Nascente",muted,int(255*ease((4-m.time)/.42f)));
        if(s.camera>.04f && !reduced){
            const int alpha=int(255*s.camera);
            u.center(Menu,270,"Ruínas do Silêncio",ivory,alpha);
            u.stamp(Filigree,960,316,alpha);
        }
        if(Ruins::prologueRoom(m.site)==2 && m.grounded && !j.journal.events.count(inscription) &&
           fabsf(m.x-576)<72 && fabsf(m.y-1056)<4){
            u.hint(960,960,pad?"Cima":"E","Examinar relevo");
            return;
        }
        if(s.hint<0 || s.opacity<=0 || (j.toast && s.hint!=Rest))return;
        constexpr const char *gamepad[]={"Analógico / direcional","Cruz","Quadrado","Círculo","Cima"};
        constexpr const char *keyboard[]={"A / D  ou  setas","Espaço","J","H","E"};
        constexpr const char *action[]={"Mover","Saltar","Atacar","Esquivar","Descansar"};
        const int alpha=reduced?255:int(255*ease(s.opacity/22.f));
        const int baseline=966, x=960, w=260+u.measure(Small,pad?gamepad[s.hint]:keyboard[s.hint]);
        u.rect(x-w/2,baseline-40,w,56,night,alpha*2/3);
        u.text(Small,x-w/2+25,baseline-4,pad?gamepad[s.hint]:keyboard[s.hint],aqua,0,alpha);
        u.text(Label,x+w/2-27,baseline-2,action[s.hint],ivory,1,alpha);
    }
};
}
