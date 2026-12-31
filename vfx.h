#pragma once
// CPU sprites use the premultiplied paintings already resident in Gallery.
#ifdef _WIN32
asm(".section .rdata,\"dr\"");
#else
asm(".section .rodata");
#endif
asm(".balign 16\ntravVfx:\n.incbin \"vfx.cfg\"\n.byte 0\n.text");
extern "C" const char travVfx[];
namespace Vfx {
enum Kind {Mote,Leaf,Spore,Drop,Ripple,Spray,Mist,Fog,Ember,Mineral,Chip,
           Step,Dash,Splash,Edge,Shard,Wave,Lume,Heal,Tell,Count};
enum Shape {Point,Box,Ring,Fan};
enum Space {World,Player,GuardianSpace};
struct Brush {
    const char *name;
    int tile;
    float aspect,spin,start,end,attack;
    Space space=World;
};
constexpr Brush brushes[]={
    {"mote",103,1,0,.55f,.4f,.25f},{"leaf",104,.92f,1.8f,.7f,.8f,.14f},
    {"spore",105,1,1,.4f,.45f,.27f},{"drop",96,1.6f,0,.5f,1,.2f},
    {"ripple",97,.22f,0,.18f,1.25f,.1f},{"spray",96,1.3f,2,.9f,.3f,.1f},
    {"mist",98,.51f,.17f,.52f,1.3f,.31f},{"fog",98,.24f,.05f,.86f,1.35f,.37f},
    {"ember",105,.44f,2,.48f,.16f,.13f},{"mineral",105,.75f,1,.46f,.3f,.21f},
    {"chip",104,.57f,6,1,.4f,.05f},{"step",98,.56f,.48f,.52f,1.62f,.14f},
    {"dash",98,.14f,0,.6f,1.22f,.08f},{"splash",96,.58f,0,.38f,1.17f,.14f},
    {"edge",105,.19f,0,1,.23f,.03f},{"shard",105,.27f,4,1,.15f,.03f},
    {"wave",97,.74f,0,.18f,1.24f,.04f},{"lume",105,.72f,5,1,.41f,.12f},
    {"heal",105,.52f,3,.52f,.44f,.14f,Player},{"tell",105,.36f,0,.4f,1,.16f,GuardianSpace}
};
static_assert(sizeof brushes/sizeof *brushes==Count,"VFX catalogue");
struct Style {float life,size,alpha,gravity,wind; unsigned a,b;};
struct Config {
    int quality=2,cap[Ruins::Count]{};
    Style style[Count]{};
    bool parse(const char *s){
        for(;s&&*s;){
            char key[16]; int i,n;
            Style v{};
            if(*s=='#'||*s=='\n'||*s=='\r'){}
            else if(sscanf(s,"quality %d",&n)==1 && unsigned(n)<=2)quality=n;
            else if(sscanf(s,"room %d %d",&i,&n)==2 && unsigned(i)<Ruins::Count && n>=64&&n<=192)cap[i]=n;
            else if(sscanf(s,"%15s %f %f %f %f %f %x %x",key,&v.life,&v.size,&v.alpha,&v.gravity,&v.wind,&v.a,&v.b)==8
                    &&v.life>=.04f&&v.life<=10&&v.size>=1&&v.size<=500&&v.alpha>=0&&v.alpha<=255
                    &&fabsf(v.gravity)<=2000&&fabsf(v.wind)<=3){
                for(i=0;i<Count&&strcmp(key,brushes[i].name);i++){}
                if(i==Count)return false;
                style[i]=v;
            }else return false;
            s=strchr(s,'\n'); if(s)++s;
        }
        for(auto &v:style)if(!v.life)return false;
        for(int &b:cap)if(!b)b=128;
        return true;
    }
};
struct Particle {
    Kind kind;
    float x,y,vx,vy,t,life,size,angle,spin,phase;
    unsigned tint;
};
struct System {
    Config cfg;
    static constexpr int side=64;
    // Packed coverage and pigment value. Individual petal, mote and drop
    // coordinates are fractions of their respective authored sprite sheets.
    unsigned short atlas[Count][side*side]{};
    Particle pool[192]{};
    int count=0,site=-2,cap=0,clock=0,land=0,energy=0,bloom=0;
    unsigned seed=0,hits=0,steps=0;
    float time=0,wind=0;
    bool boss=false, guardianAccent=false, authoredCombat=false;
    int mothPhase=-1, jellyPhase=-1, guardianPhase=-1;
    Ink view{};
    float rand01(){seed=1664525*seed+1013904223;return (seed>>8)*(1.f/16777216);}
    float sym(){return 2*rand01()-1;}
    void init(const Gallery &g){
        if(!cfg.parse(travVfx)){cfg.quality=0;return;}
#ifdef _WIN32
        char *dir=SDL_GetBasePath();
        auto path=std::string(dir?dir:"")+"vfx.cfg";SDL_free(dir);
        if(auto f=SDL_RWFromFile(path.c_str(),"rb")){
            char buf[8193]={};auto n=SDL_RWsize(f);
            Config alt=cfg;
            if(n>0&&n<=8192&&SDL_RWread(f,buf,1,n)==size_t(n)&&alt.parse(buf))cfg=alt;
            SDL_RWclose(f);
        }
#endif
        for(int i=0;i<Count;i++){
            const auto &tile=g.art[brushes[i].tile];
            float x=0,y=0,w=1,h=1;
            if(brushes[i].tile==105){x=.15f;y=.35f;w=.32f;h=.28f;}
            if(i==Mote){x=.14f;y=.86f;w=.12f;h=.08f;}
            if(i==Spray||i==Drop){x=.82f;y=.01f;w=.1f;h=.16f;}
            for(int k=0;k<side*side;k++){
                int u=int(tile.w*(x+w*(k%side+.5f)/side)),v=int(tile.h*(y+h*(k/side+.5f)/side));
                unsigned p=tile.pixels[v*tile.w+u],a=p>>24;
                unsigned value=a?std::min(255u,95+((p&255)+((p>>8)&255)+((p>>16)&255))*55/a):0;
                atlas[i][k]=(a<<8)|value;
            }
        }
    }
    static float breeze(float x,float t){return sinf(.0028f*x+t*1.42f)+.33f*sinf(.007f*x+t*2.73f);}
    bool near(float x,float y,float pad=230)const{
        return x>=view.cx-pad&&x<=view.cx+width/view.zoom+pad&&y>=view.cy-pad&&y<=view.cy+height/view.zoom+pad;
    }
    Particle *emit(Kind k,float x,float y,float vx=0,float vy=0,unsigned tint=0xffffff,float scale=1){
        if(count>=cap || (k<Step&&count>=cap-26))return nullptr;
        if(brushes[k].space==World&&!near(x,y))return nullptr;
        auto &v=cfg.style[k];
        auto &p=pool[count++];
        p={k,x,y,vx,vy,0,v.life,v.size*scale*(1+.17f*sym()),0,brushes[k].spin*sym(),rand01()*6.28f,tint};
        if(k==Mote||k==Spore||k==Mineral||k==Ember||k==Leaf)p.life*=1+.22f*sym();
        if(k==Leaf||k==Spore||k==Chip||k==Mineral)p.angle=p.phase;
        if(k==Shard||k==Edge||k==Ember)p.angle=atan2f(vy,vx);
        return &p;
    }
    void burst(Kind k,int n,float x,float y,Shape shape,float extent,float angle,float speed,unsigned tint=0xffffff){
        if(cfg.quality==1)n=(n+1)/2;
        for(int i=0;i<n;i++){
            float a=shape==Fan?angle+sym()*extent:rand01()*2*pi;
            float r=shape==Ring?extent:0,velocity=speed*(1+.43f*sym());
            float dx=shape==Box?sym()*extent:cosf(a)*r,dy=shape==Box?sym()*extent*.65f:sinf(a)*r;
            auto p=emit(k,x+dx,y+dy,velocity*cosf(a),velocity*sinf(a),tint);
            if(p&&k==Tell)p->angle=a;
        }
    }
    void environment(const Motion &m,const Light::Config &lights){
        const int profile=Ruins::profileOf(site);
        const int b=profile==Ruins::Choir?3:profile==Ruins::Vigil?4:
                    profile==Ruins::Bridge?1:Scatter::biome[profile];
        constexpr unsigned tint[]={0x9acee5,0xbc9dda,0xc7e4a9,0xffcc9a,0xe8a4b4};
        float x=view.cx+rand01()*width/view.zoom,y=view.cy+rand01()*height/view.zoom;
        if(clock%18==0){
            if(b==2)emit(Leaf,x,y,23+sym()*32,89+sym()*38,tint[b],.84f);
            if(b==2)burst(Spore,2,x,y,Box,160,0,26,tint[b]);
            else emit(b<2?Mineral:Mote,x,y,16*sym(),sym()*32,tint[b]);
        }
        if(clock%44==0){
            // Find a visible ledge for ground mist or loose stone.
            for(auto a:m.layout())if(a.x<=x&&x<a.x+a.w&&near(x,a.y,0)){
                if((b==1||b==3)&&a.ledge)emit(Chip,x,a.y+a.h+2,sym()*24,25,tint[b],.86f);
                if(a.w>=300)emit(Fog,x,a.y-42,32,0,tint[b]);
                break;
            }
        }
        if(clock%12==0&&!m.sanctum){
            int sources=0;
            for(auto &l:lights.lights)if(l.site==site&&near(l.x,l.y,l.r)){
                if(!near(l.x,l.y,65)||rand01()<(fabsf(l.x-m.x)>1300?.69f:.35f))continue;
                burst(Mote,1,l.x,l.y,Box,l.r*.55f,0,18,l.color);
                if((l.color>>16)>220&&l.bloom>.35f)
                    emit(Ember,l.x+sym()*17,l.y,21*sym(),-80-68*rand01());
                if(++sources==2)break;
            }
        }
        if(!m.sanctum)for(auto &a:lights.pools)if(a.site==site&&near(a.x,a.y,430)){
            if((clock+a.x%36)%36==0){
                auto &d=cfg.style[Drop];
                emit(Drop,a.x+sym()*a.r*.82f,a.y-.5f*d.gravity*d.life*d.life);
            }
            if(site==Ruins::Canal||(site==Ruins::Spring&&a.r<150)){
                if(clock%9==0)burst(Spray,2,a.x+sym()*a.r*.62f,a.y,Fan,1,-pi/2,204);
                if(clock%28==0)emit(Mist,a.x+sym()*72,a.y-32,sym()*57,-44);
            }
        }
    }
    void encounters(const Combat &c) {
        if (boss) {
            const auto &g = c.boss;
            unsigned hue = g.opening() > .35f ? 0xffa064 : 0x9bd7c6;
            if (guardianPhase != g.state) {
                guardianPhase = g.state;
                guardianAccent = false;
                if (g.state == Guardian::Fracture || g.state == Guardian::Fall) {
                    burst(Shard, 14, g.x, g.y - 290, Ring, 88, 0, 177, hue);
                    burst(Ember, 8, g.x, g.y - 290, Fan, 1.16f, -pi / 2, 168, hue);
                }
            }
            if (g.state == Guardian::Strike && !guardianAccent && g.activeAt(g.age)) {
                guardianAccent = true;
                if (g.move == Guardian::Spires)
                    burst(Chip, 8, g.spireX(0), g.y - 25, Fan, 1, -pi / 2, 276, hue);
                else if (g.move == Guardian::Vault)
                    burst(Chip, 12, g.x, g.y - 22, Fan, 1.33f, -pi / 2, 227, hue);
                else {
                    const auto tip = g.edge(345);
                    burst(Shard, 6, tip.x, tip.y, Fan, .69f, g.face > 0 ? -.1f : pi, 316, hue);
                }
            }
            return;
        }
        if (mothPhase != c.foe.phase) {
            const auto &v = c.foe;
            mothPhase = v.phase;
            if (v.phase == Vespera::Dive || v.phase == Vespera::BreakAway)
                burst(Mineral, 7, v.x, v.y, Fan, .92f, v.face > 0 ? pi : 0, 159, 0xebaa70);
            if (v.phase == Vespera::Fall)
                burst(Shard, 8, v.x, v.y, Ring, 61, 0, 127, 0xeac989);
        }
        if (c.pair && jellyPhase != c.nacar.phase) {
            const auto &n = c.nacar;
            jellyPhase = n.phase;
            if (n.phase == Nacar::Jet)
                burst(Spray, 7, n.x, n.y + 12, Fan, .39f, n.face > 0 ? pi : 0, 266, 0xa6ede8);
            if (n.phase == Nacar::Shatter)
                burst(Shard, 10, n.x, n.y - 16, Ring, 36, 0, 165, 0x9eeade);
        }
    }
    void feedback(const Motion &m,const Combat &c,const Light::Config &lights,float elapsed){
        unsigned soil[]={0xabe0ff,0xb8a1d7,0xc5ea82,0xf7c687,0xffb992};
        unsigned hue=soil[Scatter::biome[Ruins::profileOf(site)]];
        if(site==Ruins::Spring){
            if(m.y>=1856)hue=0xb4a2cc;
            for(auto kind:{Ruins::Dock,Ruins::Lift}){
                auto p=Ruins::level(site).find(kind);
                if(p&&fabsf(m.y-p->y)<1&&fabsf(m.x-p->x)<174)hue=0xd9985b;
            }
        }
        if(m.emitted!=steps||m.landings!=land){
            bool landing=m.landings!=land,wet=false;
            for(auto &a:lights.pools)if(a.site==site&&!boss&&fabsf(m.x-a.x)<a.r&&fabsf(m.y-a.y)<76){
                emit(Splash,m.x,a.y-30,0,0,0xffffff,landing?1:.57f);
                burst(Spray,landing?10:4,m.x,a.y,Fan,1.2f,-1.57f,246);
                emit(Ripple,m.x,a.y);
                wet=true;break;
            }
            if(!wet && !authoredCombat){
                unsigned n=std::min(10u,m.emitted-steps);
                for(unsigned i=0;i<n;i++){
                    auto &d=m.dust[(m.emitted-1-i)%48];
                    emit(Step,d.x,d.y-6,d.vx+.13f*m.vx,d.vy*.52f,hue,landing?1.3f:.74f);
                }
                if(landing)burst(Chip,4,m.x,m.y-8,Fan,1.1f,-1.57f+m.vx*.0007f,158,hue);
            }
            steps=m.emitted;land=m.landings;
        }
        if(elapsed>0){
            encounters(c);
            if(m.wall&&clock%4<2)emit(Chip,m.x+m.wall*44,m.y-93,-m.wall*64,63,hue);
            if(m.burst && !authoredCombat)emit(Dash,m.x-m.dashFace*57,m.y-125+sym()*48,-m.dashFace*231,0);
            if(c.action.active() && !authoredCombat){
                float dx=c.blade.tip.x-c.blade.grip.x,dy=c.blade.tip.y-c.blade.grip.y;
                emit(Edge,c.blade.tip.x,c.blade.tip.y,-dx*.53f,-dy*.53f,
                     c.action.kind==Cut::Down?0xffb48d:0xbdffff);
            }
            if(c.life.channel&&clock%4<2)emit(Heal,sym()*73,-15,0,-234);
            if(boss&&c.boss.state==Guardian::Tell&&clock%4<2)
                burst(Tell,2,0,-218,Ring,162,0,-235,c.boss.second?0xff906f:0xfff3b1);
        }
        if(c.life.bloom>bloom)burst(Heal,10,0,-114,Ring,48,0,130);
        bloom=c.life.bloom;
        if(hits!=c.nextSpark&&c.flash && !authoredCombat){
            constexpr unsigned colors[]={0xffe5a3,0xffbe86,0x8affff,0xffab49};
            float a=c.impactCut==Cut::Up?-pi/2:c.impactCut==Cut::Down?pi/2:c.impactDirection>0?-.24f:pi+.24f;
            unsigned tint=colors[c.material];
            if(c.material==Combat::Pearl)
                burst(Shard,c.lethal?16:10,c.point.x,c.point.y,Ring,11,0,266,tint);
            else if(c.material==Combat::Armour)
                burst(Shard,13,c.point.x,c.point.y,Fan,.69f,a,570,tint);
            else burst(Shard,c.lethal?14:8,c.point.x,c.point.y,Fan,1.08f,a,432,tint);
            emit(Wave,c.point.x,c.point.y,0,0,tint,c.lethal?1.25f:.78f);
        }
        if(c.life.energy>energy){
            bool hit=hits!=c.nextSpark&&c.flash;
            burst(Lume,6,hit?c.point.x:m.x,hit?c.point.y:m.y-130,Ring,hit?29:124,0,112);
        }
        hits=c.nextSpark; energy=c.life.energy;
    }
    void advance(float delta,const Motion &m){
        for(int i=count-1;i>=0;--i){
            auto &p=pool[i];auto &v=cfg.style[p.kind];
            float h=std::min(delta,p.life-p.t);
            p.t+=h;
            p.x+=h*(p.vx+v.wind*(wind+27*sinf(p.phase+p.t*3)));
            p.y+=h*(p.vy+.5f*h*v.gravity);
            p.vy+=h*v.gravity;p.angle+=p.spin*h;
            if(p.life-p.t<.00001f){
                auto k=p.kind;float x=p.x,y=p.y;
                pool[i]=pool[--count];
                if(k==Drop)emit(Ripple,x,y,0,0,0xffffff,.67f);
            }else if(p.kind==Lume){
                float f=std::min(1.f,2*h/(p.life-p.t));
                p.x=mix(p.x,m.x,f);p.y=mix(p.y,m.y-125,f);
            }
        }
    }
    void update(Ink screen,const Motion &m,const Combat &c,const Light::Config &lights){
        view=screen;
        if(!cfg.quality||m.site<0){site=-2;count=0;return;}
        cap=cfg.cap[Ruins::profileOf(m.site)]*(cfg.quality==2?2:1)/2;
        if(count>cap)count=cap;
        wind=22*breeze(m.x,m.time);
        if(site!=m.site||boss!=m.sanctum||time>m.time||m.time-time>.5f){
            count=0;site=m.site;boss=m.sanctum;seed=11939+Ruins::roomSeed(site);
            mothPhase=jellyPhase=guardianPhase=-1;
            guardianAccent=false;
            time=m.time;land=m.landings;steps=m.emitted;hits=c.nextSpark;energy=c.life.energy;bloom=c.life.bloom;
            for(clock=1;clock<=120;++clock){
                advance(1.f/60,m);
                if(cfg.quality==2||(clock/8)%2==0)environment(m,lights);
            }
            clock=120;
        }
        float elapsed=m.time-time;
        int ticks=int(m.time*60+.5f)-int(time*60+.5f);
        time=m.time;
        for(int i=0;i<ticks;i++){
            advance(1.f/60,m);++clock;
            if(cfg.quality==2||(clock/8)%2==0)environment(m,lights);
        }
        feedback(m,c,lights,ticks>0?elapsed:0);
    }
    void draw(const Motion &m,const Combat &c,bool front,unsigned grade){
        for(int i=0;i<count;i++){
            auto &p=pool[i];Kind k=p.kind;
            if((k>=Step)!=front)continue;
            auto &b=brushes[k];auto &v=cfg.style[k];
            float u=p.t/p.life,x=p.x,y=p.y;
            if(b.space==Player){x+=m.x;y+=m.y;}
            if(b.space==GuardianSpace){x+=c.boss.x;y+=c.boss.y;}
            if(k==Ember||k==Spore||k==Mineral)x+=14*sinf(p.t*3+p.phase);
            if(k==Leaf)x+=24*sinf(p.t*3+p.phase);
            if(!near(x,y,p.size))continue;
            float a=Motion::ease(u/b.attack)*(1-Motion::ease((u-b.attack)/(1-b.attack)));
            if(k==Shard||k==Edge||k==Wave)a=1-Motion::ease(u);
            float w=p.size*view.zoom*mix(b.start,b.end,Motion::ease(u));
            float h=w*b.aspect;
            if(k==Mote||k==Spore||k==Mineral)a*=.84f+.16f*sinf(p.t*5+p.phase);
            if(k==Leaf)h*=.23f+.77f*fabsf(cosf(p.t*3.1f+p.phase));
            if(a*v.alpha<2||w<.7f)continue;
            unsigned color=blend2(v.a,v.b,int(256*u));
            color=Grading::modulate(Grading::modulate(color,p.tint),grade);
            float angle=p.angle+(k==Leaf?.45f*sinf(p.t*4+p.phase):0);
            stamp(k,(x-view.cx)*view.zoom,(y-view.cy)*view.zoom,w,h,angle,color,int(a*v.alpha));
        }
    }
    void stamp(int k,float x,float y,float w,float h,float angle,unsigned color,int opacity){
        float co=cosf(angle),si=sinf(angle);
        int rx=int(.5f*(fabsf(w*co)+fabsf(h*si)))+1,ry=int(.5f*(fabsf(w*si)+fabsf(h*co)))+1;
        int l=std::max(0,int(x)-rx),r=std::min(width,int(x)+rx+1);
        float du=side*co/w,dv=-side*si/h;
        for(int j=std::max(0,int(y)-ry);j<std::min(height,int(y)+ry+1);j++){
            float u=side*.5f+(l+.5f-x)*du+(j+.5f-y)*side*si/w;
            float v=side*.5f+(l+.5f-x)*dv+(j+.5f-y)*side*co/h;
            for(int z=l;z<r;z++,u+=du,v+=dv){
                if(u<0||v<0||u>=side||v>=side)continue;
                unsigned s=atlas[k][int(v)*side+int(u)];
                int alpha=((s>>8)*opacity)>>8;
                if(alpha<2)continue;
                unsigned pigment=blend2(0,color,s&255);
                auto &dst=view.buf[j*width+z];
                dst=blend2(dst,0xff000000|pigment,alpha);
            }
        }
    }
};
}
