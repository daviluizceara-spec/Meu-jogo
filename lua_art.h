#pragma once
#include "profiling.h"
#include "actor.h"
#include "combat_fx_art.h"
#include "lua_data.h"

namespace Lua {

inline const char *panorama(int site) {
    static const char *names[] = {
        "lua_nascente_distante", "lua_arquivo_distante", "lua_xisto_distante",
        "lua_xisto_distante", "lua_arquivo_distante", "lua_nascente_distante",
        "lua_jardim_distante", "lua_arquivo_distante", "lua_santuario_distante",
        "lua_santuario_distante",
    };
    return unsigned(site) < sizeof(names)/sizeof(*names) ? names[site] : nullptr;
}

struct Art {
    using Atlas = CombatFeedback::Atlas;
    Atlas::Image images[Count];
    std::vector<uint32_t> silhouette[Count];
    struct Lip { int left, right, y, foundation; bool ledge; };
    std::vector<Lip> lips[Ruins::Count];

    bool load() {
#ifdef PS4
        Data file("/app0/assets/lua-art.bin");
#else
        Data file("assets/lua-art.bin");
#endif
        char magic[4];
        uint32_t count=0;
        if (!file.read(magic,4) || memcmp(magic,"LUA2",4) ||
            !file.read(&count,4) || count!=Count) return false;
        std::vector<char> packed;
        for(int i=0;i<Count;++i) {
            auto &image=images[i];
            if (!Atlas::readImage(file,image,packed,512))return false;
            silhouette[i]=coverage(image);
        }
        if (file.remaining()) return false;
        for (int site=0;site<Ruins::Count;++site) {
            if (!Ruins::world().contains(site)) continue;
            const auto &level=Ruins::level(site);
            for (int i=0;i<level.count;++i) {
                const auto b=level.blocks[i];
                if (b.y<=0 || b.x+b.w<=0 || b.x>=level.w) continue;
                for (int x=b.x, end=b.x+b.w;x<end;) {
                    int next=end, covered=x;
                    if (!b.ledge) for (int j=0;j<level.count;++j) {
                        const auto p=level.blocks[j];
                        if (p.ledge || p.y+p.h!=b.y) continue;
                        if (p.x<=x) covered=std::max(covered,p.x+p.w);
                        else next=std::min(next,p.x);
                    }
                    if (covered>x) {x=covered;continue;}
                    const int mid=(x+next)/2;
                    int foundation=level.h;
                    for (int j=0;j<level.count;++j) {
                        const auto p=level.blocks[j];
                        if (p.y>b.y && mid>=p.x && mid<p.x+p.w)
                            foundation=std::min(foundation,p.y);
                    }
                    lips[site].push_back({x,next,b.y,foundation,b.ledge});
                    x=next;
                }
            }
        }
        return true;
    }

    size_t bytes() const {
        size_t total=0;
        for (const auto &s:images) total+=s.pixels.size()*sizeof(unsigned);
        return total;
    }

    static Frame sample(const Clip &clip,float seconds) {
        int t=int(seconds*1000)%clip.span;
        for (int i=0;i<clip.count;++i) if (t<clip.ends[i]) return clip.frames[i];
        return clip.frames[0];
    }

    // Axis-aligned compositor. Decorations are rejected before pixel sampling,
    // and the whole image stays in the shared bank across adjacent rooms.
    static std::vector<uint32_t> coverage(const Atlas::Image &image){
        std::vector<uint32_t> result(image.h);
        for(int y=0;y<image.h;++y) {
            const auto *row=image.pixels.data()+y*image.w;
            int a=0,b=image.w;
            while(a<b && !(row[a]>>24))++a;
            while(b>a && !(row[b-1]>>24))--b;
            result[y]=unsigned(a)<<16|unsigned(b);
        }
        return result;
    }
    void rect(Ink view,Frame frame,int x,int y,int wide,int tall,int alpha=256) const {
        rectImage(view,images[frame],x,y,wide,tall,alpha,nullptr,silhouette[frame].data());
    }

    static void rectImage(Ink view,const Atlas::Image &s,int x,int y,int wide,int tall,int alpha,
                          const float *sway=nullptr,const uint32_t *silhouette=nullptr) {
        const float left=(x-view.cx)*view.zoom, top=(y-view.cy)*view.zoom;
        const float w=abs(wide)*view.zoom,h=tall*view.zoom;
        if (w<1 || h<1 || left+w<=0 || top+h<=0 || left>=width || top>=height) return;
        const int a=std::max(0,int(ceilf(left))), b=std::min(width,int(ceilf(left+w)));
        const int c=std::max(0,int(ceilf(top))), d=std::min(height,int(ceilf(top+h)));
        const float dx=s.w/w,dy=s.h/h;
        uint16_t column[width];
        for (int k=a;k<b;++k) {
            const int u=std::min(int((k-left)*dx),int(s.w)-1);
            column[k]=wide<0 ? s.w-1-u : u;
        }
        for (int j=c;j<d;++j) {
            const int v=std::min(int((j-top)*dy),int(s.h)-1);
            int start=a,end=b,shift=0;
            if(sway){
                const float u=(j-top)/h*12;
                const int strip=std::min(11,int(u));
                shift=int(roundf(mix(sway[strip],sway[strip+1],u-strip)*view.zoom));
                start=std::max(start,-shift);
                end=std::min(end,width-shift);
            }
            if(silhouette){
                const unsigned span=silhouette[v];
                const int lo=span>>16, hi=span&65535;
                if(lo>=hi)continue;
                start=std::max(start,int(ceilf(left+(wide<0?s.w-hi:lo)/dx)));
                end=std::min(end,int(ceilf(left+(wide<0?s.w-lo:hi)/dx)));
            }
            const auto *row=s.pixels.data()+v*s.w;
            auto *dest=view.buf+j*width;
            for (int i=start;i<end;++i) {
                const auto p=row[column[i]];
                if (p>>24)
                    dest[i+shift]=(p>>24)==255 && alpha==256?p:Nascente::over(dest[i+shift],alpha==256?p:blend2(0,p,alpha));
            }
        }
    }

    void foot(Ink view,Frame frame,int x,int y,int w,int h=0,int opacity=256) const {
        const auto &s=images[frame];
        if (!h) h=abs(w)*s.h/s.w;
        rect(view,frame,x-abs(w)/2,y-h,w,h,opacity);
    }

    static int nearbyFloor(const Ruins::Level &level,int x,int y) {
        int floor=y,dist=170;
        for (int i=0;i<level.count;++i) {
            auto b=level.blocks[i];
            if (x>b.x+22 && x<b.x+b.w-22 && abs(b.y-y)<dist) {
                dist=abs(b.y-y);
                floor=b.y;
            }
        }
        return floor;
    }

    struct Family { Frame material, floor, support, low, high; };
    static const Family &family(int site) {
        constexpr static Family styles[] = {
            {material_arquitetura,arquitetura_piso_continuo,terreno_calcario_arco_ponte,
             terreno_calcario_aqueduto,arquitetura_arco_inteiro},
            {material_terreno_xisto,terreno_xisto_piso,terreno_xisto_suporte,
             terreno_xisto_parede_vertical,terreno_xisto_arco},
            {material_terreno_jardim,terreno_jardim_piso,terreno_jardim_tronco,
             terreno_jardim_parede_esquerda,terreno_jardim_arco},
            {material_terreno_ruinas,terreno_ruinas_piso,terreno_ruinas_pilar,
             arquitetura_arco_inteiro,interiores_estante},
            {material_terreno_santuario,terreno_santuario_piso,terreno_santuario_pilar,
             terreno_santuario_arco,terreno_santuario_vitral},
        };
        constexpr static unsigned index[]={0,3,1,1,3,0,2,3,4,4};
        return styles[index[site]];
    }

    void scenery(Ink view,const Motion &m) const {
        TRAV_ZONE("Painted scenery");
        using namespace Ruins;
        const auto &level=Ruins::level(m.site);
        const auto &style=family(m.site);
        struct Vista { Frame frame; short x,y,w,h; uint8_t opacity; };
        // The rooms share a palette family, with a distinct centre of focus
        // per composition. Coordinates refer to the current campaign.
        static const Vista vistas[Ruins::Count][5]={
            {{terreno_calcario_aqueduto,1890,1800,1810,870,177},{arquitetura_arco_inteiro,555,1460,970,870,218},
             {terreno_calcario_dreno,2720,2340,1030,650,209},{arquitetura_arco_partido,3420,1664,625,630,196}},
            {{arquitetura_arco_inteiro,1514,2200,1480,1360,183},{terreno_ruinas_pilar,2750,1980,385,1540,207},
             {arquitetura_arco_partido,1235,1680,894,898,175},{terreno_santuario_estandarte,2108,1420,133,500,173}},
            {{terreno_xisto_arco,3074,1807,1790,819,176},{arquitetura_ponte_madeira,2510,1455,1580,620,223},
             {terreno_xisto_parede_vertical,628,1160,910,1060,171},{arquitetura_arco_partido,4900,1235,1410,660,167}},
            {{terreno_xisto_parede_vertical,1350,3376,1360,1740,208},{terreno_xisto_suporte,4580,3690,1320,1690,197},
             {marcos_pilar_xisto,2290,1640,1020,1380,180},{terreno_xisto_recesso,3650,5100,1760,990,178},
             {terreno_xisto_arco,5080,4750,1020,760,208}},
            {{interiores_estante,2050,2068,1510,1160,203},{interiores_estante,3580,1815,-1060,1100,184},
             {terreno_ruinas_porta,633,1190,666,790,208},{interiores_tapecaria,4530,1710,322,1130,196},
             {arquitetura_arco_inteiro,2700,900,1020,735,173}},
            {{terreno_calcario_aqueduto,3140,2230,2430,1000,211},{terreno_calcario_arco_ponte,5350,2490,1900,1150,197},
             {terreno_calcario_dreno,460,2496,1090,1060,224},{terreno_calcario_trecho_aqueduto,7120,3136,1850,920,204}},
            {{terreno_jardim_arco,1900,2215,1920,1300,193},{terreno_jardim_tronco,394,1810,-1000,1440,219},
             {terreno_jardim_tronco,3540,1940,1040,1360,212},{terreno_jardim_trepadeira,2800,960,525,760,166}},
            {{interiores_vitral,3420,2150,820,1190,199},{arquitetura_arco_inteiro,3420,2730,1460,1720,227},
             {terreno_ruinas_pilar,1820,2730,450,1650,191},{interiores_tapecaria,5900,1980,480,1160,184},
             {terreno_santuario_lectern,4730,2608,420,385,216}},
            {{terreno_santuario_arco,2910,1152,1530,1070,218},{terreno_santuario_vitral,2800,925,635,700,166},
             {terreno_santuario_estandarte,3370,965,-230,640,176},{interiores_porta_arco,5040,1456,1160,1090,199}},
            {{marcos_santuario,1140,1410,1480,1150,190},{terreno_santuario_arco,1630,1184,1060,1230,219},
             {terreno_santuario_estandarte,730,1090,248,660,188},{marcos_estatua,2530,1184,-650,965,209}},
        };
        Ink middle=view;
        middle.cx=int(view.cx*.78f +(level.w-Motion::viewW)*.11f);
        middle.cy=int(view.cy*.86f +(level.h-Motion::viewH)*.07f);
        foot(middle,style.high,level.w*3/5,level.h*4/5,level.w/2,level.h/2,74);
        for (const auto &s:vistas[m.site]) if (s.opacity)
            foot(view,s.frame,s.x,s.y,s.w,s.h,s.opacity);

        if (m.site==Bell) {
            for (int n=0;n<level.n;++n) if (level.points[n].kind==BellStep) {
                const auto &point=level.points[n];
                foot(view,travas_sino_idle,point.x,point.y,242,0,224);
            }
        }
    }

    void terrain(Ink view,const Motion &m) const {
        TRAV_ZONE("Playable terrain");
        const auto &style=family(m.site);
        // Supports end on the nearest floor; they sit behind both playable
        // terrain and the character. Keep deep shafts open in the middle.
        for (auto b:lips[m.site]) {
            int span=b.right-b.left, drop=b.foundation-b.y;
            if (!b.ledge || span<112 || drop<58 || drop>1120) continue;
            foot(view,style.support,(b.left+b.right)/2,b.foundation,std::min(span*4/5,620),
                 drop,drop<450?224:159);
        }

        const auto &texture=images[style.material];
        const int ox=view.project(view.cx),oy=view.project(view.cy);
        for (auto b:m.layout()) {
            if (b.ledge) continue;
            const int x=std::max(0,view.project(b.x)-ox),end=std::min(width,view.project(b.x+b.w)-ox);
            const int top=std::max(0,view.project(b.y)-oy),bottom=std::min(height,view.project(b.y+b.h)-oy);
            if (x>=end || top>=bottom) continue;
            const int offset=((x+ox)%texture.w+texture.w)%texture.w;
            for (int j=top;j<bottom;++j) {
                const unsigned *source=texture.pixels.data()+(((j+oy)%texture.h+texture.h)%texture.h)*texture.w;
                unsigned *dest=view.buf+j*width;
                for (int k=x,u=offset;k<end;u=0) {
                    const int n=std::min(end-k,int(texture.w)-u);
                    memcpy(dest+k,source+u,n*sizeof(unsigned));
                    k+=n;
                }
            }
        }
        for (auto b:lips[m.site]) {
            const int span=b.right-b.left;
            if (view.project(b.right)-ox<0 || view.project(b.left)-ox>width ||
                view.project(b.y)-oy>height || view.project(b.y+113)-oy<0) continue;
            const int bays=(span+519)/520;
            for (int i=0;i<bays;++i) {
                const int x=b.left+i*span/bays, w=b.left+(i+1)*span/bays-x;
                const int h=Gallery::clamp(w/4,19,b.ledge?88:104);
                rect(view,style.floor,x,b.y,(i&1)?-w:w,h);
            }
        }
    }

    void props(Ink view,const Motion &m,const Journey *journey,int rest) const {
        using namespace Ruins;
        const auto &level=Ruins::level(m.site);
        const float t=m.time;
        for (int n=0;n<level.n;++n) {
            const auto &p=level.points[n];
            switch (p.kind) {
            case Seat: {
                const bool active=rest || (journey && journey->checkpoint==m.site);
                foot(view,active?recompensas_banco_aceso:recompensas_banco_apagado,p.x,p.y,202);
                if (active) Nascente::lightPool(view,view.project(p.x-view.cx),view.project(p.y-view.cy)-45,75,38,0xffffd09e,65);
                break;
            }
            case Dock:
                foot(view,m.flags&Ferry?mecanismos_balsa_ativa:mecanismos_balsa_travada,p.x,p.y+10,265);
                break;
            case Lift:
                foot(view,m.flags&Victory?mecanismos_guincho_ativo:mecanismos_guincho_fechado,p.x,p.y,188);
                break;
            case Font:
                foot(view,interiores_fonte_bacia,p.x,p.y,216);
                break;
            case Lever:
                foot(view,m.flags&p.lock?mecanismos_alavanca_ativa:mecanismos_alavanca_fechada,p.x,p.y,107);
                break;
            case Landmark:
                if (m.site==Spring || m.site==Bell || m.site==Steps || m.site==Vigil) break;
                foot(view,recompensas_farol_aceso,p.x,p.y,117);
                break;
            default: break;
            }
        }
        if (m.site==Archive) {
            if (auto p=level.find(Secret)) {
                foot(view,m.flags&Discovered?segredos_tecido_aberto:sample(tecido_vento,t),
                     p->x,p->y,204,265,235);
            }
        }
        if (m.site==Canal && !(m.flags&Glass))
            if (auto p=level.find(Crystal)) foot(view,segredos_vidro_intacto,p->x,p->y,153,209,216);
        if (m.site==Bridge)
            foot(view,m.flags&Gate?mecanismos_escada_soltar:mecanismos_escada_enrolada,610,1184,95,156,215);
        if (m.site==Garden)
            foot(view,m.flags&Passage?mecanismos_berco_baixo:mecanismos_berco_alto,2784,2784,243,0,224);

        struct Patch { short x,y,w; Frame head; };
        static const Patch garden[Ruins::Count][3]={
            {{398,1456,112,vegetacao_samambaia_00},{842,1456,87,vegetacao_grama_00},{1460,1248,128,marcos_brotos_lume}},
            {{470,1664,77,vegetacao_grama_00},{1676,2208,128,marcos_trepadeira},{2800,1168,119,interiores_lampiao}},
            {{1010,1184,156,vegetacao_samambaia_00},{2180,1184,101,interiores_lampiao},{4248,1808,109,marcos_ramo_rubro}},
            {{1498,1184,134,marcos_brotos_lume},{2700,2480,109,marcos_brotos_lume},{4630,3960,95,vegetacao_samambaia_00}},
            {{1500,1056,121,interiores_lampiao},{2470,754,160,interiores_mesa_pergaminho},{3870,2080,163,interiores_nicho}},
            {{815,2496,116,vegetacao_samambaia_00},{3600,1552,104,vegetacao_grama_00},{6910,3136,144,marcos_trepadeira}},
            {{2326,2128,150,terreno_jardim_arbusto},{3000,688,117,vegetacao_flor_00},{2705,2784,104,marcos_cogumelos}},
            {{396,2560,99,travas_braseiro},{2843,2784,91,interiores_castical},{4901,2608,108,travas_braseiro}},
            {{2770,1152,90,vegetacao_flor_00},{3075,1152,135,interiores_lampiao},{5214,1456,123,marcos_ramo_rubro}},
            {{410,1184,98,interiores_castical},{751,1184,186,marcos_ramo_rubro},{2590,1184,135,interiores_lampiao}},
        };
        for (const auto &a:garden[m.site]) {
            Frame frame=a.head;
            if (frame==vegetacao_samambaia_00) frame=sample(samambaia_vento,t+a.x*.021f);
            if (frame==vegetacao_grama_00) frame=sample(grama_vento,t+a.x*.021f);
            if (frame==vegetacao_flor_00) frame=sample(flor_vento,t+a.x*.021f);
            foot(view,frame,a.x,nearbyFloor(level,a.x,a.y),a.w);
        }

    }

    void foreground(Ink view,const Motion &m,bool reduced) const {
        if (reduced) return;
        const auto &level=Ruins::level(m.site);
        // Keep framing at the margins; the character and contact line
        // remain unoccluded. Drift is keyed to world time and room position.
        Frame frame=sample(m.site==Ruins::Garden?folhas:m.site==Ruins::Steps?poeira:lume,m.time);
        for (int j=0;j<3;++j) {
            const int x=412+(level.w-640)*j/3+int(37*sinf(m.time*.81f+j));
            const int y=level.h/2+int(54*cosf(m.time+j));
            foot(view,frame,x,y,85,68,105);
        }
    }

    void hero(Actor &rig,Ink view,const Motion &m,const Combat &combat,const HeroAnimation::Player *anim,
              float scale,unsigned color,int motionFace=0) const {
        const auto &attack=combat.action;
        Frame frame=Hero_idle_00;
        int age=anim?anim->age:0;
        if (attack.kind!=Cut::None) {
            const auto style=attack.style();
            // Three complete painted sets were supplied. Retain the original
            // authored articulation for the other attacks' distinct poses.
            if (style!=Attacks::Standing && style!=Attacks::Rising && style!=Attacks::Plunge) {
                rig.draw(view.buf,m,attack,view.zoom,scale,color,anim,motionFace);
                return;
            }
            const Frame across[]={Hero_attack_windup,Hero_attack_strike,Hero_attack_follow,Hero_attack_recover};
            const Frame up[]={Hero_up_windup,Hero_up_strike,Hero_up_extend,Hero_up_recover};
            const Frame down[]={Hero_down_windup,Hero_down_strike,Hero_down_strike,Hero_down_recover};
            const auto &timing=attack.timing();
            const auto *poses=attack.kind==Cut::Up?up:attack.kind==Cut::Down?down:across;
            frame=poses[attack.tick<timing.first?0:attack.tick<=timing.last?1:attack.tick<timing.cancel?2:3];
            if (attack.rebound>1) frame=Hero_pogo_rebound;
        } else {
            auto state=anim?anim->state:!combat.life.alive()?HeroAnimation::Death:
                combat.evading()?HeroAnimation::Dodge:m.stun?HeroAnimation::Hurt:
                !m.grounded?(m.vy<0?HeroAnimation::Rise:HeroAnimation::Fall):
                fabsf(m.vx)>460?HeroAnimation::Run:fabsf(m.vx)>28?HeroAnimation::Walk:HeroAnimation::Idle;
            using namespace HeroAnimation;
            const int stride=std::min(3,std::max(0,int(m.phase*4)));
            switch (state) {
            case Idle: frame=sample(player_idle,m.time);break;
            case Walk: frame=Frame(Hero_walk_00+stride);break;
            case Run: frame=Frame(Hero_run_00+stride);break;
            case Stop: frame=age<10?Hero_land_00:Hero_land_01;break;
            case Takeoff: frame=Hero_jump_takeoff;break;
            case Rise: frame=Hero_jump_rise;break;
            case Apex: frame=Hero_jump_apex;break;
            case Fall: case Brace: frame=Hero_jump_fall;break;
            case Land: frame=age<8?Hero_land_00:Hero_land_01;break;
            case GroundDash:case AirDash: frame=Hero_dash;break;
            case WallSlide: frame=age%36<18?Hero_wall_slide:Hero_wall_slide_alt;break;
            case WallJump: frame=age<6?Hero_wall_push:Hero_wall_jump;break;
            case Heal: frame=age<15?Hero_heal_start:Hero_heal_hold;break;
            case HealEnd: frame=Hero_heal_end;break;
            case Hurt: frame=age<10?Hero_hurt_00:Hero_hurt_01;break;
            case Death: frame=Hero_defeat;break;
            case Interact: frame=Hero_crouch;break;
            case Charge: frame=Hero_attack_windup;break;
            case Dodge: frame=Hero_dodge;break;
            default: break;
            }
        }
        if (m.immunity && !m.collapse && (int(m.time*18)&1))
            color=Grading::modulate(color,0xe1d3d6);
        Atlas::paint(view,images[frame],{m.x,m.y},scale,0,m.face,256,color);
    }
};
}
