#pragma once
#include "region.h"
#include "fauna.h"

namespace Rope {
constexpr const char *crossing="corda.santuario.travessia";
constexpr const char *bridge="corda.canal.ponte";
constexpr const char *springLoot="corda.nascente.deposito";
constexpr const char *canalLoot="corda.canal.deposito";
constexpr int castTicks=19, reach=1100;
constexpr float minLength=100.f;

enum Phase { Free, Casting, Swing, Pulling, Returning, Release };
struct Line {
    Phase phase=Free;
    const Ruins::Point *ring=nullptr;
    Point2 end{},from{};
    int age=0, enemy=-1;
    float length=0, angular=0;
    unsigned used=0;
    bool tug=false;
    float retract=1;

    static unsigned mark(const Ruins::Point *p) {
        if(!p)return 0;
        if(p->key=="corda.santuario.anel")return 1;
        if(p->key=="corda.nascente.anel")return 2;
        if(p->key=="corda.canal.primeiro")return 4;
        if(p->key=="corda.canal.segundo")return 8;
        return 0;
    }
    static Point2 shoulder(const Motion &m){return {m.x,m.y-180};}
    void enter(Phase next){phase=next;age=0;}
    void cancel(){
        if(phase==Casting||phase==Swing||phase==Pulling)enter(Returning);
        tug=false;
    }
    bool lineOfSight(const Motion &m,Point2 p) const {
        auto q=shoulder(m);
        return m.clearLine(q.x,q.y,p.x,p.y);
    }
    void cast(const Motion &m,const Input &in,const Ruins::Level &level,const Fauna::Field &field) {
        ring=nullptr;enemy=-1;
        const float horizontal=in.axis, vertical=in.down?1.f:in.up?-1.f:0.f;
        const bool directed=fabsf(horizontal)>.22f || vertical!=0;
        Point2 direction{directed?horizontal:float(m.face),directed?vertical:-.55f};
        float norm=hypotf(direction.x,direction.y);
        direction={direction.x/norm,direction.y/norm};
        const auto q=shoulder(m);
        float best=1e9f;
        auto candidate=[&](Point2 p,int limit) {
            const float dx=p.x-q.x,dy=p.y-q.y,r=hypotf(dx,dy);
            if(r<88||r>limit)return false;
            const float alignment=(dx*direction.x+dy*direction.y)/r;
            if(directed && alignment<.48f)return false;
            const float cost=r+(1-alignment)*(directed?925:365);
            if(cost>=best||!lineOfSight(m,p))return false;
            best=cost;
            end=p;
            return true;
        };
        for(int n=0;n<level.n;++n){
            auto &a=level.points[n];
            if((a.kind==Ruins::RopeAnchor||a.kind==Ruins::RopePull)&&candidate({float(a.x),float(a.y)},reach)){
                ring=&a;enemy=-1;
            }
        }
        for(int n=0;n<field.count;++n) {
            const auto &e=field.enemies[n];
            if(e.species==Fauna::Esporo&&e.alive()&&!e.committed()&&candidate({e.x,e.y-90},590)){
                ring=nullptr;enemy=n;
            }
        }
        if(!ring && enemy<0) {
            end={q.x+direction.x*320,q.y+direction.y*320};
            // Failing casts stop at the first obstruction along the chosen ray.
            float low=0,high=1;
            if(!lineOfSight(m,end)){
                for(int k=0;k<8;++k){
                    float mid=(low+high)*.5f;
                    if(lineOfSight(m,{q.x+(end.x-q.x)*mid,q.y+(end.y-q.y)*mid}))low=mid;
                    else high=mid;
                }
                end={q.x+(end.x-q.x)*low,q.y+(end.y-q.y)*low};
            }
        }
        from=q;
        enter(Casting);
    }
    void prepare(Motion &m,Input &in,const Combat &c,Cut cut,const Ruins::Level &l,const Fauna::Field &field){
        if(!m.knows(Abilities::Rope)||c.lab.open||!c.life.alive()||c.life.channel||m.stun||c.evading()){
            cancel();return;
        }
        if((phase==Swing||phase==Pulling) && (in.rope||in.tap||in.dash||cut!=Cut::None)){
            enter(Release);
            in.rope=false;
            return;
        }
        if(phase==Free && in.rope && cut==Cut::None && c.action.kind==Cut::None && !m.burst)
            cast(m,in,l,field);
        in.swinging=phase==Swing;
        if(in.swinging){
            in.jump=true;
            m.held=true;
            in.heal=false;
            in.evade=false;
            m.grace=m.wallGrace=m.buffer=0;
        }
    }
    void constrain(Motion &m){
        const auto q=shoulder(m);
        float dx=q.x-end.x,dy=q.y-end.y,r=hypotf(dx,dy);
        if(r<.001f)return;
        dx/=r;dy/=r;
        const float radial=m.vx*dx+m.vy*dy;
        angular=(m.vx*dy-m.vy*dx)/std::max(r,100.f);
        if(r<=length)return;
        const float x=m.sweepX(end.x+dx*length),targetY=end.y+dy*length+180;
        float y=targetY;
        if(targetY<m.y)y=m.ceiling(x,targetY);
        else for(auto b:m.layout())if(Motion::overlaps(x,b)&&m.y<=b.y&&targetY>=b.y)y=fminf(y,b.y);
        if(y<m.y-1)m.grounded=false;
        m.x=x;m.y=y;
        if(radial>0){m.vx-=radial*dx;m.vy-=radial*dy;}
        const float constrained=hypotf(m.x-end.x,m.y-180-end.y);
        if(constrained>length+28)enter(Returning);
    }
    void step(Motion &m,const Input &in,Fauna::Field &field) {
        ++age;
        if(m.stun||m.collapse){cancel();return;}
        if(phase==Casting){
            if(age<castTicks)return;
            if(enemy>=0){
                const auto &e=field.enemies[enemy];
                end={e.x,e.y-90};
                if(!e.alive()||e.committed()) {enter(Returning);return;}
            }
            auto q=shoulder(m);
            const float r=hypotf(end.x-q.x,end.y-q.y);
            if((!ring&&enemy<0)||r>reach+48||!lineOfSight(m,end)){enter(Returning);return;}
            length=limit(r,minLength,float(reach));
            if(enemy>=0 || ring->kind==Ruins::RopePull){
                if(enemy>=0){
                    auto &e=field.enemies[enemy];
                    e.enter(Fauna::Hurt);
                    e.readyIn=65;
                }
                enter(Pulling);
            } else {
                used|=mark(ring);
                enter(Swing);
                m.grounded=false;
                m.vy=fminf(m.vy,-75);
            }
        } else if(phase==Swing) {
            if(!lineOfSight(m,end)){enter(Returning);return;}
            length=limit(length+(in.down?480.f:in.up?-535.f*retract:0)*dt,minLength,float(reach));
            constrain(m);
        } else if(phase==Pulling) {
            if(enemy>=0) {
                auto &e=field.enemies[enemy];
                if(!e.alive()||e.committed()){enter(Returning);return;}
                end={e.x,e.y-90};
                if(!lineOfSight(m,end)){enter(Returning);return;}
                e.readyIn=std::max(e.readyIn,14);
                if(age>13&&age<45&&fabsf(m.x-e.x)>190)e.moving(m,limit((m.x-e.x)*.055f,-9,9),true);
            }
            if(age>=58){tug=ring!=nullptr;enter(Release);}
        } else if((phase==Returning||phase==Release)&&age>=22)enter(Free);
    }
    Point2 tip(Point2 hand) const {
        float t=1;
        if(phase==Casting)t=Motion::ease(age/float(castTicks));
        if(phase==Returning||phase==Release)t=1-Motion::ease(age/22.f);
        return {mix(hand.x,end.x,t),mix(hand.y,end.y,t)};
    }
};
}
