#pragma once
#include "animation_bank.h"
#include "profiling.h"
#include "lua_art.h"
#include "vivo_data.h"
#include "vivo_motion.h"
#include "vivo_sites.h"

namespace Vivo {
namespace MotionFx=travessia::vivo;

struct Art {
    using Image=CombatFeedback::Atlas::Image;
    Image frames[Count];
    std::vector<uint32_t> silhouette[Count];
    double clock=0;
    float prevTime=0;
    int prevSite=-2;
    struct Bird { double lift=-100; bool away=false; } fauna[Ruins::Count];
    bool load(){
#ifdef PS4
        Data f("/app0/assets/vivo-art.bin");
#else
        Data f("assets/vivo-art.bin");
#endif
        char tag[4]; uint32_t n;
        if(!f.read(tag,4)||memcmp(tag,"VIV1",4)||!f.read(&n,4)||n!=Count) return false;
        std::vector<char> packed;
        for(int i=0;i<Count;++i){
            auto &s=frames[i];
            if(!CombatFeedback::Atlas::readImage(f,s,packed,512))return false;
            silhouette[i]=Lua::Art::coverage(s);
        }
        return !f.remaining();
    }
    void advance(const Motion &m){
        const double delta=m.time-prevTime;
        if(prevSite==m.site && delta>=0) clock+=std::min(delta,.25);
        prevSite=m.site;prevTime=m.time;
    }
    static int contact(const Ruins::Level &l,int x,int y,int reach) {
        int best=-1;
        for(int k=0;k<l.count;++k) {
            auto p=l.blocks[k];
            if(x<p.x+22||x>p.x+p.w-22||abs(y-p.y)>=reach) continue;
            best=p.y;reach=abs(y-p.y);
        }
        return best;
    }
    void sprite(Ink view,Frame id,int x,int y,int wide,int alpha=256,
                float wind=0,bool hanging=false,int tall=0) const {
        const auto &s=frames[id];
        const int h=tall?tall:abs(wide)*s.h/s.w;
        const float ax=wide>0?s.x:s.w-s.x;
        const int left=x-int(abs(wide)*ax/s.w), top=y-int(h*s.y/s.h);
        if(view.project(left+abs(wide)+24-view.cx)<0 || view.project(left-view.cx-24)>width ||
           view.project(top+h+12-view.cy)<0 || view.project(top-view.cy-12)>height) return;
        float strips[13];
        if(wind) for(int row=0;row<=12;++row)
            strips[row]=MotionFx::deform(0,row/12.f,abs(wide),h,clock,x*.017f,wind,hanging).x;
        Lua::Art::rectImage(view,s,left,top,wide,h,alpha,wind?strips:nullptr,silhouette[id].data());
    }
    struct Scene { Frame mid,near,curtain; short x,base; uint8_t wind; };
    static const Scene &scene(int site) {
        static const Scene list[]={
            {parallax_ponte_distante,parallax_tronco_raizes,parallax_copa_rubra,1240,1456,6},
            {parallax_espiras_distantes,parallax_pilar_hera,parallax_cortina_vinhas,1490,1664,3},
            {parallax_ponte_distante,parallax_penhasco,parallax_cortina_vinhas,2970,1184,8},
            {parallax_picos_distantes,parallax_penhasco,parallax_cortina_vinhas,4070,3968,10},
            {parallax_espiras_distantes,parallax_balcao,parallax_cortina_vinhas,2640,2080,2},
            {parallax_ponte_distante,parallax_pilar_hera,parallax_copa_rubra,910,2496,5},
            {parallax_espiras_distantes,parallax_arco_raizes,parallax_copa_rubra,1660,2128,7},
            {parallax_espiras_distantes,parallax_torre,parallax_cortina_vinhas,3620,2784,4},
            {parallax_ponte_distante,parallax_balcao,parallax_cortina_vinhas,2800,1152,6},
            {parallax_espiras_distantes,parallax_arco_raizes,parallax_copa_rubra,1200,1184,2},
        };
        return list[site];
    }
    static Ink plane(Ink view,const Scene &s,float depth) {
        view.cx=int(view.cx*depth+(s.x-1440)*(1-depth));
        view.cy=int(view.cy*depth+(s.base-1040)*(1-depth));
        return view;
    }
    void scenery(Ink view,const Motion &m) const {
        TRAV_ZONE("Parallax scenery");
        const auto &s=scene(m.site);
        sprite(plane(view,s,.38f),s.mid,s.x,s.base-110,1330,110);
        sprite(plane(view,s,.65f),s.near,s.x+285,s.base,670,98);
    }
    void atmosphere(Ink view,const Motion &m,const Lua::Art &lua,bool reduced) const {
        TRAV_ZONE("Water and atmosphere");
        using namespace Ruins;
        const auto &s=scene(m.site);
        unsigned count=0;
        auto source=waterSources(m.site,count);
        for(unsigned i=0;i<count;++i) {
            auto f=source[i];
            const int h=f.basin-f.lip;
            lua.foot(view,Lua::terreno_calcario_dreno,f.x,f.lip+16,f.w+22,61,226);
            lua.foot(view,Lua::Art::sample(Lua::cascata,float(clock)+f.x*.003f),f.x,f.basin,f.w,h,202);
            sprite(view,i&1?agua_fx_cascata_fina:agua_fx_cascata_larga,f.x,f.lip,
                   f.w,92+int(17*sinf(float(clock)*3+i)),0,false,h);
            sprite(view,agua_fx_superficie_agua,f.x,f.basin-8,f.w*2,98);
            sprite(view,agua_fx_espuma,f.x,f.basin-10,f.w,160);
            float phase=MotionFx::waterPhase(clock+i*.41,.37f);
            sprite(view,agua_fx_onda,f.x,f.basin-1,int(f.w*(.7f+phase)),int(137*sinf(phase*pi)));
            if(!reduced) {
                sprite(view,agua_fx_spray,f.x,f.basin-28,f.w*2,85);
                for(int k=0;k<3;++k) {
                    float u=MotionFx::waterPhase(clock+k*.31,.78f);
                    sprite(view,agua_fx_gota,f.x+int((k-1)*f.w*.2f),f.lip+int(h*u),11,int(165*sinf(u*pi)));
                }
            }
        }
        if(m.site==Bell||m.site==Archive||m.site==Choir)
            sprite(view,agua_fx_feixe,s.x-275,s.base-300,135,72,0,false,470);
        if(m.site==Steps||m.site==Garden)
            sprite(view,agua_fx_nevoa,s.x+int(80*sinf(float(clock)*.31f)),s.base-20,780,74);
    }
    void life(Ink view,const Motion &m,bool reduced,const AnimationBank::Bank<8> *animation=nullptr){
        using namespace Ruins;
        const auto &s=scene(m.site);
        const auto &l=level(m.site);
        const int plantX=s.x-334, plantY=contact(l,plantX,s.base,250);
        if(plantY>=0){
            const float touched=std::max(0.f,1.f-fabsf(m.x-plantX)/144.f);
            sprite(view,parallax_samambaia_frente,plantX,plantY,119,219,
                   reduced?0:s.wind+(fabsf(m.y-plantY)<110?touched*15:0));
        }
        const int ceiling=contact(l,s.x+566,s.base-650,355);
        if(ceiling>=0) sprite(view,m.site==Choir||m.site==Shrine?vida_extra_bandeira:vida_extra_vinha,
                             s.x+566,ceiling+22,99,196,reduced?0:s.wind,true);
        if(m.site==Vigil||m.site==Shrine||m.site==Choir) {
            const auto *lamp=l.find(m.site==Vigil?Seat:Landmark);
            if(lamp) sprite(view,m.site==Vigil?agua_fx_chama_vela:agua_fx_chama_braseiro,
                           lamp->x,lamp->y-75,29,int(214*MotionFx::light(clock,lamp->x*.01f)));
        }
        const bool bird=m.site==Spring||m.site==Bridge||m.site==Vigil;
        if(!bird&&m.site!=Archive&&m.site!=Garden) return;
        const int x=s.x+(m.site==Spring?-330:m.site==Bridge?330:-440);
        const int y=contact(l,x,s.base,270);
        if(y<0) return;
        auto &state=fauna[m.site];
        const bool near=fabsf(m.x-x)<194&&fabsf(m.y-y)<170;
        if(near&&!state.away&&clock>=state.lift+5) state.lift=clock;
        state.away=near;
        const float age=float(clock-state.lift);
        const float t=limit((age-.20f)/3.8f,0,1);
        const bool flying=t>0&&t<1;
        Frame frame;
        if(bird) frame=flying?(int(age*8)&1?vida_extra_ave_asa_alta:vida_extra_ave_asa_baixa):
                             age<.2f?vida_extra_ave_agacha:vida_extra_ave_pousada;
        else {
            constexpr Frame wings[]={vida_extra_mariposa_alta,vida_extra_mariposa_media,
                                     vida_extra_mariposa_baixa,vida_extra_mariposa_media};
            frame=flying?wings[unsigned(age*13)%4]:vida_extra_mariposa_repouso;
        }
        const float u=sinf(t*pi);
        const int px=x+int(u*u*270),py=y-int(u*232+u*sinf(t*18)*19);
        if(!bird && animation){
            const float phase=flying?fmodf(age*3,1.f):Motion::ease((age-4)/.34f);
            animation->paint(view,flying?5:6,phase,{float(px),float(py)},.48f,1,232);
        }else sprite(view,frame,px,py,bird?66:34,232);
    }
    void foreground(Ink view,const Motion &m,bool reduced) const {
        if(reduced)return;
        const auto &s=scene(m.site);
        const auto &l=Ruins::level(m.site);
        const int top=contact(l,202,s.base-840,450);
        if(top>=0 && m.x>520) sprite(plane(view,s,1.15f),s.curtain,202,top,268,133,s.wind,true);
        const int count=m.site==Ruins::Steps?5:3;
        for(int i=0;i<count;++i) {
            auto leaf=MotionFx::driftingLeaf(clock,140*i+177*m.site,520,430,8+i);
            const auto &image=frames[m.site==Ruins::Archive?agua_fx_lume:vida_extra_folha];
            CombatFeedback::Atlas::paint(view,image,{s.x-485+i*242+leaf.position.x,s.base-660+leaf.position.y},
                                         float(12+i*3)/image.w,leaf.angle*pi/180,1,int(130*leaf.alpha));
        }
    }
};
}
