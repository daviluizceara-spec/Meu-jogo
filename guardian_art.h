#pragma once
#include "profiling.h"
#include "ink.h"
#include "nascente.h"
#include "spring_stream.h"
#include "animation_bank.h"

struct GuardianArt {
    using Atlas=CombatFeedback::Atlas;
    Atlas::Image images[Forgotten::Images];
    AnimationBank::Bank<6> continuity;
    struct Span {int first,last;};
    std::vector<Span> silhouette[2];
    size_t residentBytes() const {
        size_t n=continuity.bytes();
        for(const auto &frame:images)n+=frame.pixels.size()*sizeof(unsigned);
        return n;
    }
    bool load() {
#ifdef PS4
        Data file("/app0/assets/lua-guardian.bin");
        const char *animation="/app0/assets/anim-guard.bin";
#else
        Data file("assets/lua-guardian.bin");
        const char *animation="assets/anim-guard.bin";
#endif
        char magic[4];
        uint32_t count=0;
        if(!file.read(magic,4)||memcmp(magic,"G17V",4)||!file.read(&count,4)||count!=Forgotten::Images)return false;
        std::vector<char> packed;
        for(auto &image:images)if(!Atlas::readImage(file,image,packed,2048))return false;
        if(file.remaining())return false;
        for(int layer=0;layer<2;++layer) {
            const auto &f=images[Forgotten::img_estrutura+layer];
            for(int row=0;row<f.h;++row){
                auto *p=f.pixels.data()+row*f.w;
                int first=0,last=f.w;
                while(first<last && !(p[first]>>24))++first;
                while(last>first && !(p[last-1]>>24))--last;
                silhouette[layer].push_back({first,last});
            }
        }
        return continuity.load(animation);
    }
    void stamp(Ink i,int image,Point2 p,float scale,int face=1,int alpha=256,float tilt=0) const {
        Atlas::paint(i,images[image],p,scale,tilt,face,alpha);
    }
    // Axis-aligned compositor for the large painted layers and waterfall cards.
    void layer(Ink i,int image,float x,float y,float w,float h,int alpha=256) const {
        auto &s=images[image];
        x=(x-i.cx)*i.zoom;y=(y-i.cy)*i.zoom;
        w*=i.zoom;h*=i.zoom;
        const int left=std::max(0,int(ceilf(x))),right=std::min(width,int(ceilf(x+w)));
        const int top=std::max(0,int(ceilf(y))),bottom=std::min(height,int(ceilf(y+h)));
        if(left>=right||top>=bottom)return;
        const float dx=s.w/w,dy=s.h/h;
        uint16_t columns[width];
        for(int k=left;k<right;++k)columns[k]=uint16_t(std::min(int((k-x)*dx),int(s.w)-1));
        const bool opaque=image==Forgotten::img_fundo;
        const int coverage=image-Forgotten::img_estrutura;
        for(int j=top;j<bottom;++j){
            const int v=std::min(int((j-y)*dy),int(s.h)-1);
            const auto *row=s.pixels.data()+v*s.w;
            auto *dest=i.buf+j*width;
            if(opaque) {
                for(int k=left;k<right;++k)dest[k]=row[columns[k]];
                continue;
            }
            int start=left,end=right;
            if(unsigned(coverage)<2) {
                const auto span=silhouette[coverage][v];
                start=std::max(start,int(ceilf(x+span.first/dx)));
                end=std::min(end,int(ceilf(x+span.last/dx)));
            }
            for(int k=start;k<end;++k) {
                unsigned p=row[columns[k]];
                if(p>>24)dest[k]=Nascente::over(dest[k],alpha==256?p:blend2(0,p,alpha));
            }
        }
    }
    void background(Ink i,const Guardian &b) const {
        TRAV_ZONE("Boss arena composition");
        using namespace Forgotten;
        constexpr float scale=2.06f, W=1672*scale,H=941*scale;
        const float left=1380-W*.5f, top=900-743*scale;
        const float cam=(i.cx+60.f);
        const float bg=left+cam*.85f;
        std::fill_n(i.buf,width*height,0xff0a172b);
        layer(i,img_fundo,bg,top,W,H);
        for(const auto &f:falls) {
            const unsigned t=b.clockTicks+f.offset;
            const int p=(t/flowTicks)%8,r=t%flowTicks;
            layer(i,img_flow_00+p,bg+f.x*scale,top+f.y*scale,f.w*scale,f.h*scale,f.opacity*(flowTicks-r)/flowTicks);
            if(r)layer(i,img_flow_00+(p+1)%8,bg+f.x*scale,top+f.y*scale,f.w*scale,f.h*scale,f.opacity*r/flowTicks);
        }
        layer(i,img_estrutura,left+cam*.57f,top,W,H);
        const float flare=b.arenaFlare();
        if(flare>.02f)
            Nascente::lightPool(i,i.project(int(b.x)-i.cx),i.project(int(b.y)-i.cy),
                                280,28,0xffe081ab,int(101*flare));
        for(int j=0;j<15;++j){
            const int x=340+(173*j+int(b.clock*(17+j%4)))%2100;
            const int y=526+(87*j+int(b.clock*(26+j%4)))%346;
            i.disc(x-i.cx,y-i.cy,j%3?2:3,b.second?0xf09cb4:0x99bfee,32+j%4*13);
        }
        layer(i,img_piso_e_moldura,left,top,W,H);
    }
    void draw(Ink &i,const Guardian &b,bool debug) const {
        using namespace Forgotten;
        const bool field=b.state!=Guardian::Gone;
        if(!b.waiting&&field){
            stamp(i,img_raiz_vertical,{17,b.y},1.04f,1,165);
            stamp(i,img_raiz_vertical,{2748,b.y},1.04f,-1,165);
        }
        if(b.state==Guardian::Tell) {
            const bool ground=b.move==Guardian::Spires||b.move==Guardian::Area;
            const float mark=ground?b.lock:b.move==Guardian::Vault?b.x+b.face*209:b.x+b.face*160;
            const int pulse=int(60+83*Motion::ease(b.age/62.f));
            if(b.move==Guardian::Missile)
                i.line(int(b.x+b.face*151)-i.cx,int(b.y-154)-i.cy,int(b.x+b.face*241)-i.cx,int(b.y-154)-i.cy,0xffa0ab,pulse,2);
            else {
                const int half=b.move==Guardian::Area?236:b.move==Guardian::Spires?95:101;
                i.line(int(mark)-half-i.cx,int(b.y)-i.cy-3,int(mark)+half-i.cx,int(b.y)-i.cy-3,
                       b.second?0xe484a2:0xe9ce9e,pulse,2);
                i.disc(int(mark)-i.cx,int(b.y)-i.cy-5,7,b.second?0xffa7bd:0xffdfa4,pulse);
            }
        }
        const float retreat=b.state==Guardian::Hurt?-b.face*18*sinf(b.age*pi/34.f):
                            b.recoil?-b.face*9*sinf(b.recoil*pi/11.f):0;
        if(b.state==Guardian::Stalk || b.state==Guardian::Hurt){
            const auto &c=b.clip();
            const int tick=b.walking && b.state==Guardian::Stalk?b.gait:b.age;
            const float phase=c.loop?AnimationBank::loop(tick,c.ends[c.n-1]):float(tick)/c.ends[c.n-1];
            const int offset=b.second?3:0;
            const auto &idle=b.second?fase2_idle:fase1_idle;
            const float scale=1.53f*images[idle.frames[0]].h/214.f;
            // The recoil deforms the silhouette about the feet, without changing stance geometry.
            const float settle=b.state==Guardian::Hurt?.025f*sinf(pi*limit(phase,0,1))*b.face:0.f;
            continuity.paint(i,offset+(b.state==Guardian::Hurt?2:int(b.walking)),phase,
                             {b.x,b.y},scale,b.face,256,settle);
        }else stamp(i,b.frame(),{b.x+retreat,b.y},1.53f,b.face,b.state==Guardian::Gone?170:256);
        if(b.state==Guardian::Strike) {
            const int opacity=int(245*(1-Motion::ease((b.age-5)/31.f)));
            if(b.move==Guardian::Reap||b.move==Guardian::Rush)
                stamp(i,img_arco,{b.x+b.face*119,b.y-149},.94f,b.face,opacity);
            if(b.move==Guardian::Vault) {
                stamp(i,img_impacto,{b.x+b.face*212,b.y-7},.9f,b.face,opacity);
                stamp(i,img_fragmentos,{b.x+b.face*214,b.y-80},.6f,b.face,opacity);
            }
            if(b.move==Guardian::Spires)stamp(i,img_raiz_vertical,{b.lock,b.y},.9f,1,opacity);
            if(b.move==Guardian::Area)stamp(i,img_raizes_area,{b.lock,b.y},.88f,1,opacity);
        }
        if(b.state==Guardian::Fracture&&b.age>=phase_change1)
            stamp(i,img_raiz_vertical,{b.x,b.y},1.28f,b.face,int(215*sinf(pi*limit((b.age-phase_change1)/192.f,0,1))));
        if(b.shotLife) {
            float angle=atan2f(b.velocity.y,fabsf(b.velocity.x))*b.face;
            stamp(i,img_projetil_rastro,b.shot,.48f,b.face,190,angle);
            stamp(i,img_projetil,b.shot,.48f,b.face,255,angle);
        }
        if((b.state==Guardian::Gone||(b.state==Guardian::Fall&&b.age>=victory2))&&!b.coreTaken)
            stamp(i,img_nucleo_da_nascente,{b.coreX,b.y-108+7*sinf(b.clock*2.1f)},.48f);
        if(debug) {
            if(b.vulnerable())for(int j=0;j<3;++j) {
                auto d=b.body(j);
                i.disc(int(d.center.x)-i.cx,int(d.center.y)-i.cy,int(d.radius),0x8adebe,170,2);
            }
            b.hazards([&](Blade hit,float r){
                i.line(int(hit.grip.x)-i.cx,int(hit.grip.y)-i.cy,int(hit.tip.x)-i.cx,int(hit.tip.y)-i.cy,0xff3956,105,int(r));
            });
        }
    }
    UiAnim::Meter health;
    UiAnim::Track<3> color;
    bool lastPhase=false,meterReady=false,reduce=false;
    void updateUi(const Guardian &b,double ms,bool restart,bool lessMotion){
        reduce=lessMotion;
        const unsigned phase=b.second?0xbd3959:0xa92e4d;
        if(restart||!meterReady){
            health.reset(b.hp);
            color.set(UiAnim::rgb(phase));
            lastPhase=b.second;
            meterReady=true;
        }
        health.update(b.hp,ms,reduce,true);
        if(reduce)color.set(UiAnim::rgb(phase));
        else{
            color.advance(ms);
            if(lastPhase!=b.second)color.to(UiAnim::rgb(phase),460,UiAnim::Ease::InOut);
        }
        lastPhase=b.second;
    }
    void overlay(Ink &i, const Guardian &b) {
        using namespace Interface;
        Canvas ui{i.buf};
        using namespace UiAnim;
        float enter=b.waiting?0:b.state==Guardian::Arrival?reveal(b.introAge()-Forgotten::entry9,140):1;
        float leave=b.state==Guardian::Fall?reveal(b.age-101,112,Ease::InOut):b.state==Guardian::Gone?1:0;
        if(reduce){
            enter=!b.waiting && (b.state!=Guardian::Arrival||b.introAge()>=Forgotten::entry9);
            leave=b.state==Guardian::Gone||(b.state==Guardian::Fall&&b.age>=213);
        }
        float visibility=enter*(1-leave);
        if(visibility>0){
            int a=int(visibility*255);
            if(!reduce)ui.dy=int(16*(1-visibility));
            float fill=!reduce&&b.state==Guardian::Arrival?reveal(b.introAge()-Forgotten::entry9,135,Ease::InOut):1;
            float hp=meterReady&&health.target==b.hp?health.shown.get():float(b.hp);
            float trail=meterReady&&health.target==b.hp?health.loss.get():hp;
            auto &box=UiV3::bossFill;
            int lost=int(box[2]*limit(trail*fill/Guardian::maximum,0,1));
            int actual=int(box[2]*limit(hp*fill/Guardian::maximum,0,1));
            ui.rect(box[0],box[1],box[2],box[3],night,a);
            ui.rect(box[0],box[1],lost,box[3],0xcbb2a0,a);
            ui.rect(box[0],box[1],actual,box[3],meterReady?rgb(color.value):garnet,a);
            ui.inBox(BossRail,UiV3::rail,a);
            const auto terminal=[&](const int *box,bool right){
                int slide=reduce?0:int(24*(1-enter))*(right?1:-1);
                ui.stamp(Terminal,box[0]+box[2]/2+slide,box[1]+box[3]/2,a,right);
            };
            terminal(UiV3::bossLeft,false);
            terminal(UiV3::bossRight,true);
            ui.stamp(Filigree,960,1000,a);
            const int name=b.state==Guardian::Arrival&&!reduce?
                int(a*reveal(b.introAge()-Forgotten::entry9,133,Ease::InOut)):a;
            ui.center(Menu,930,"O GUARDIÃO ESQUECIDO",ivory,name);
            ui.dy=0;
        }
        if(b.state==Guardian::Fall && b.age>170){
            int a=reduce?255:int(255*reveal(b.age-170,55));
            ui.rect(0,0,width,height,night,a*103/255);
            ui.stamp(Crest,960,233,a);
            ui.center(Heading,UiV3::victory[1]+45,"Guardião vencido",bright,a);
            ui.stamp(Filigree,960,454,a);
        }
        if (b.state == Guardian::Arrival && !b.waiting) {
            int band = reduce?0:int(86*(1-enter));
            for (int j = 0; j < band; ++j) {
                i.line(0, j, 1919, j, 0x080710);
                i.line(0, height - 1 - j, 1919, height - 1 - j, 0x080710);
            }
            float title=reduce?(b.introAge()>Forgotten::entry7&&b.introAge()<Forgotten::entry9?1.f:0.f):reveal(b.introAge()-Forgotten::entry7,66)*(1-reveal(b.introAge()-Forgotten::entry9,84,Ease::InOut));
            if (title > 0) {
                int Y = 193 - (reduce?0:int(title*14));
                for (int r = -74; r <= 74; r++)
                    i.line(320, Y + r, 1600, Y + r, 0x0d0b1c,
                           int(202 * title * (1 - Motion::ease((abs(r) - 31) / 43.f))));
                ui.center(Heading,Y+16,"O Guardião Esquecido",bright,int(title*255));
                ui.center(Small,Y+80,"Sentinela do Santuário",ivory,int(255*title));
                int length = int(473 * title);
                i.line(960 - length, Y + 48, 960 + length, Y + 48, 0xf6c687, int(238 * title));
                i.diamond(960, Y + 48, 8, 15, 0xffecba, int(255 * title));
            }
        }
    }
};
