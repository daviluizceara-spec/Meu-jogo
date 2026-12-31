#pragma once
#include "actor.h"
#include "passage.h"
#include <algorithm>

namespace Interactive {
struct Profile {
    int art, fragments, hp, recoil, delay, low, high, minLife, maxLife, bendIn, bendOut;
    int left, right, height;
    float ratio,minSpeed,maxSpeed,dust;
    bool plant,solid;
};
struct Placement { int room,type,x,y; };
#include "interativos_data.h"

// Shared by the silhouette and the CPU light grid. Angles are shear slopes
// in the existing top-anchored foliage renderer.
inline float vineSwing(float time,int x,const Motion *hero){
    float wind=.056f*sinf(time*1.4f+x*.03f);
    float contact=hero?Motion::ease(1-fabsf(hero->x-x)/178)*limit(hero->vx/3100,-.029f,.029f):0;
    return limit(wind+contact,-.06993f,.06993f);
}
struct Prop {
    int type=0,x=0,y=0,hp=0,recoil=0,pending=0;
    float scale=1,bend=0;
    unsigned lastSwing=0;
    int direction=1, vertical=0;
    bool broken=false;
    const Profile &profile()const { return profiles[type]; }
    int height()const {return int(profile().height*scale+.5f);}
    int state()const {
        if(broken)return 2;
        return (profile().plant?fabsf(bend)>.38f:hp<profile().hp)?1:0;
    }
};
struct Fragment {
    int sprite=0,age=0,life=0,bounces=0;
    float x=0,y=0,vx=0,vy=0,angle=0,spin=0,scale=1;
};
struct Event {
    unsigned sequence=0;
    int type=0,x=0,y=0,direction=0;
    bool valid=false,breaking=false;
};

// Compare the same weapon sweep used by combat with the material's hit area.
inline bool intersects(Blade b,float left,float top,float right,float bottom){
    float lo=0,hi=1;
    auto axis=[&](float a,float z,float min,float max){
        float d=z-a;
        if(fabsf(d)<.001f)return a>=min&&a<=max;
        float u=(min-a)/d,v=(max-a)/d;
        lo=fmaxf(lo,fminf(u,v));hi=fminf(hi,fmaxf(u,v));
        return lo<=hi;
    };
    return axis(b.grip.x,b.tip.x,left,right)&&axis(b.grip.y,b.tip.y,top,bottom);
}

struct State {
    static constexpr int capacity=24;
    Prop props[capacity]{};
    Fragment shards[debrisLimit]{};
    Event event;
    int count=0,gate=-1,site=-1,shardCount=0;
    unsigned seed=0,lastBladeSwing=0;
    Blade lastBlade{};
    float random(){
        seed=seed*1664525u+1013904223u;
        return float(seed>>16)/65536;
    }
    void add(int type,int x,int y,int wallHeight=0){
        if(count>=capacity)return;
        auto &p=props[count++];
        p=Prop{};
        p.type=type;p.x=x;p.y=y;p.hp=p.profile().hp;
        p.scale=(wallHeight?wallHeight:p.profile().ratio*Motion::tall)/p.profile().height;
    }
    void enter(const Motion &m,int flags){
        site=m.site;count=shardCount=0;gate=-1;
        lastBladeSwing=0;event.valid=false;seed=1457u+17u*unsigned(site);
        if(site<0||m.sanctum)return;
        const auto &l=Ruins::level(site);
        for(auto a:placements)
            if(a.room==site&&a.y>0&&a.x>=24&&a.x<l.w-24&&l.supports(a.x-8,a.y)&&l.supports(a.x+8,a.y))
                add(a.type,a.x,a.y);
        if(site!=Ruins::Archive&&site!=Ruins::Garden)return;
        auto door=l.find(Ruins::Exit,concealedDoor);
        if(!door||!door->hidden||(door->side!=Ruins::Right&&door->side!=Ruins::Left))return;
        gate=count;
        add(site==Ruins::Archive?archiveWall:gardenWall,door->x+(door->side==Ruins::Left?60:-60),door->y,door->h);
        if(flags&Ruins::Discovered){
            props[gate].broken=true;
            props[gate].hp=0;
        }
    }
    bool closed()const {return gate>=0&&!props[gate].broken;}
    bool blocks(const Ruins::Point &p)const {return p.id==concealedDoor&&p.hidden&&closed();}
    Block barrier()const{
        const auto &p=props[gate];
        return {p.x-38,p.y-p.height(),76,p.height(),false};
    }
    void send(const Prop &p,bool breaking){
        event={event.sequence+1,p.type,p.x,p.y-p.height()/3,p.direction,true,breaking};
    }
    void scatter(const Prop &p,const Motion &m){
        if(fabsf(m.x-p.x)>1200||fabsf(m.y-p.y)>1000)return;
        const auto &f=p.profile();
        int n=std::min(maxBurst,f.low+int(random()*(1+f.high-f.low)));
        // Limestone has its own dust color. Its angular pieces come from
        // cropped parts of the supplied fractured pose. Roots use leaves.
        int first=f.art+3,total=f.fragments;
        if(p.type==archiveWall){first=spriteCount-3;total=3;}
        if(p.type==gardenWall){first=profiles[7].art+3;total=profiles[7].fragments;}
        if(!total)return;
        for(int i=0;i<n&&shardCount<debrisLimit;i++){
            float spread=random()*1.5f-.75f;
            float angle=(p.direction>0?-.6f:pi+.6f)+spread;
            if(f.solid&&i%3==0)angle=(p.direction>0?pi+.28f:-.28f)+spread;
            if(p.vertical)angle=(p.vertical<0?-pi*.5f:.45f*pi)+spread;
            float speed=mix(f.minSpeed,f.maxSpeed,random())*Motion::tall;
            auto &piece=shards[shardCount++];
            piece={first+i%total,0,int(mix(float(f.minLife),float(f.maxLife),random())),0,
                   p.x+(random()-.5f)*p.height()*.53f,p.y-p.height()*(.23f+random()*.46f),
                   cosf(angle)*speed,sinf(angle)*speed,spread,(random()-.5f)*(f.plant?9:16),
                   (f.plant?.22f:.37f)*(random()*.65f+.7f)};
        }
    }
    void simulate(const Motion &m){
        for(int i=0;i<shardCount;){
            auto &s=shards[i];
            if(++s.age>=s.life){s=shards[--shardCount];continue;}
            bool leaf=(s.sprite>=profiles[6].art&&s.sprite<spriteCount-3);
            float oldY=s.y;
            s.vy+=(leaf?440.f:1370.f)*dt;
            s.x+=s.vx*dt;
            s.y+=s.vy*dt;
            s.angle+=s.spin*dt;
            if(s.vy>0&&s.bounces<2){
                for(auto b:m.layout())if(s.x>=b.x&&s.x<b.x+b.w&&oldY<=b.y-5&&s.y>=b.y-5){
                    s.y=b.y-5;s.vy=-s.vy*.26f;s.vx*=.53f;s.spin*=.48f;s.bounces++;break;
                }
            }else if(s.bounces>=2){s.y=oldY;s.vy=0;s.vx*=.89f;s.spin*=.9f;}
            ++i;
        }
    }
    bool step(const Motion &m,const Combat &c,CombatFeedback::Feed *feedback=nullptr){
        simulate(m);
        bool opened=false,active=c.action.active()&&c.swingSerial;
        const auto blade=active?c.blade:Blade{};
        for(int i=0;i<count;i++){
            auto &p=props[i];
            if(p.broken)continue;
            const auto &f=p.profile();
            if(p.recoil)--p.recoil;
            if(p.pending){
                if(!--p.pending){
                    p.broken=true;
                    scatter(p,m);send(p,true);
                    opened|=i==gate;
                }
                continue;
            }
            if(f.plant){
                bool contact=fabsf(m.x-p.x)<112&&m.y>=p.y-p.height()-16&&m.y<=p.y+45;
                float bend=contact?limit(m.vx/310,-1,1):0;
                p.bend=approach(p.bend,bend,1.f/(contact?f.bendIn:f.bendOut));
            }
            if(!active||p.lastSwing==c.swingSerial||fabsf(m.x-p.x)>p.height()+520||fabsf(m.y-p.y)>760)
                continue;
            float left=p.x+f.left*p.scale,right=p.x+f.right*p.scale;
            if(f.solid){left=p.x-45;right=p.x+45;}
            bool hit=false;
            int samples=lastBladeSwing==c.swingSerial?4:1;
            for(int k=1;k<=samples&&!hit;k++){
                float u=float(k)/samples;
                Blade sweep=blade;
                if(samples>1){
                    sweep.grip={mix(lastBlade.grip.x,blade.grip.x,u),mix(lastBlade.grip.y,blade.grip.y,u)};
                    sweep.tip={mix(lastBlade.tip.x,blade.tip.x,u),mix(lastBlade.tip.y,blade.tip.y,u)};
                }
                hit=intersects(sweep,left,p.y-p.height(),right,p.y+4);
            }
            // Check approach to the near face, so terrain cannot be cut
            // through and the temporary wall does not occlude its own hit.
            float nearX=m.x<p.x?left-1:right+1;
            float nearY=limit(m.y-135,p.y-p.height()+1,p.y-1);
            if(!hit||!m.clearLine(m.x,m.y-135,nearX,nearY))continue;
            p.lastSwing=c.swingSerial;p.direction=c.action.direction;
            p.vertical=c.action.kind==Cut::Up?-1:c.action.kind==Cut::Down?1:0;
            p.recoil=f.recoil;
            if(!--p.hp)p.pending=std::max(1,f.delay);
            send(p,false);
            if (feedback && !f.plant) {
                const auto material=p.type==1 || p.type==gardenWall ? CombatFeedback::Material::wood : CombatFeedback::Material::stone;
                const float angle=p.vertical ? p.vertical*pi*.5f : (p.direction>0?-.24f:pi+.24f);
                const auto point=Combat::nearest(blade,nearX,nearY);
                feedback->push({CombatFeedback::Cue::confirmed_hit,point,angle,.62f,p.direction,0,material});
            }
        }
        if(active){lastBlade=blade;lastBladeSwing=c.swingSerial;}
        else lastBladeSwing=0;
        return opened;
    }
};
}
