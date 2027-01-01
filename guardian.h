#pragma once
#include "vespera.h"
#include "forgotten_data.h"

struct Guardian {
    enum State { Arrival, Stalk, Tell, Strike, Rest, Fracture, Fall, Gone, Hurt };
    enum Move { Rush, Reap, Vault, Spires, Missile, Area };
    enum Cue { Toll = 1 << 26, Grind = 1 << 27, Impact = 1 << 28, Ignite = 1 << 29, Farewell = 1 << 30 };
    static constexpr int maximum=26, intro=Forgotten::entryEnd, change=Forgotten::phase_changeEnd, ending=Forgotten::victoryEnd;
    static constexpr const char *core="nucleo_da_nascente";
    static constexpr const char *defeated="boss.guardiao_esquecido.vencido";
    static constexpr const char *seen="boss.guardiao_esquecido.entrada";
    State state=Arrival;
    Move move=Rush;
    int hp=maximum,age=0,face=-1,count=0,recoil=0,staggerCooldown=0,shotLife=0,saveRetry=0;
    float x=1930,y=900,clock=0,from=0,dest=0,lock=0,coreX=1930;
    bool second=false,spent=false,tagged=false,waiting=true,shortIntro=false,walking=false,coreTaken=false;
    Point2 shot{},shotOld{},velocity{};
    const Forgotten::Clip &attackClip() const {
        using namespace Forgotten;
        switch(move) {
        case Rush:return investida; case Reap:return arco; case Vault:return vertical;
        case Spires:return raiz; case Missile:return projetil; case Area:return area;
        }
        return arco;
    }
    int introAge() const {return shortIntro?age*4:age;}
    const Forgotten::Clip &clip() const {
        using namespace Forgotten;
        switch(state) {
        case Arrival:return entrada;
        case Tell:case Strike:case Rest:return attackClip();
        case Fracture:return transicao;
        case Fall:case Gone:return derrota;
        case Hurt:return second?fase2_hurt:fase1_hurt;
        default:return second?(walking?fase2_walk:fase2_idle):(walking?fase1_walk:fase1_idle);
        }
    }
    int gait=0;
    int frame() const {
        using namespace Forgotten;
        if(state==Arrival) {
            int t=introAge();
            if(t<entry4)return img_fase1_dormant;
            if(t<entry5) return img_fase1_rise_mid;
            if(t<entry6) return img_fase1_rise;
            return fase1_idle.frames[((t-entry6)/fase1_idle.ends[0])%2];
        }
        auto &c=clip();
        int t=state==Stalk && walking?gait:age;
        if(state==Fracture && age>=c.ends[c.n-2])
            return fase2_idle.frames[((age-c.ends[c.n-2])/fase2_idle.ends[0])%2];
        if(state==Strike)t+=c.active;
        if(state==Rest)t+=c.recover;
        if(state==Gone)t=ending;
        if(c.loop)t%=c.ends[c.n-1];
        for(int i=0;i<c.n-1;++i) if(t<c.ends[i])return c.frames[i];
        return c.frames[c.n-1];
    }
    bool alive() const {return hp>0;}
    bool vulnerable() const {return state==Stalk||state==Tell||state==Strike||state==Rest||state==Hurt;}
    bool locked() const {return (state==Arrival&&!waiting)||state==Fracture||state==Fall;}
    bool activeAt(int t) const {return t>=0 && t<attackClip().recover-attackClip().active;}
    float opening() const {return state==Fracture?Motion::ease((age-Forgotten::phase_change1)/92.f):second?1:0;}
    float arenaFlare() const {return state==Fracture?opening()*.64f:state==Strike?.38f:0;}
    float camera() const {
        if(state==Arrival&&!waiting)
            return Motion::ease(introAge()/185.f)*(1-Motion::ease((introAge()-Forgotten::entry9)/204.f));
        if(state==Fracture)return Motion::ease(age/60.f)*Motion::ease((change-age)/82.f)*.58f;
        if(state==Fall)return Motion::ease(age/60.f)*Motion::ease((ending-age)/68.f)*.74f;
        return 0;
    }
    Disc body(int j) const {
        if(j==0)return {{x+face*19,y-281},69};
        if(j==1)return {{x-face*18,y-190},102};
        return {{x-face*4,y-91},91};
    }
    void enter(State value) {state=value;age=0;gait=0;walking=false;}
    int hurt(int, Cut, bool,int damage=1) {
        if(!vulnerable()||tagged) return 0;
        tagged=true;
        hp=hp>damage ? hp-damage : 0;
        if(!hp) {
            shotLife=0;
            coreX=limit(x+face*123,385,2400);
            enter(Fall);
            return 0;
        }
        if(!second && hp<=maximum/2) {
            shotLife=0;
            enter(Fracture);
        } else if((state==Rest||state==Stalk)&&!staggerCooldown&&!shotLife) {
            staggerCooldown=108;
            enter(Hurt);
        } else recoil=11;
        return 0;
    }
    void plan(const Motion &m) {
        face=m.x<x?-1:1;
        float distance=fabsf(m.x-x);
        constexpr Move first[]={Rush,Vault,Reap};
        constexpr Move later[]={Spires,Missile,Area};
        move=(second?later:first)[count++%3];
        from=x;
        lock=limit(m.x,170,2590);
        dest=limit(x+face*limit(distance-160,120,535),235,2525);
        spent=false;
        enter(Tell);
    }
    template<class F> void hazards(F emit) const {
        if(shotLife) emit(Blade{shotOld,shot},29.f);
        if(state!=Strike || !activeAt(age) || move==Missile)return;
        if(move==Spires)
            emit(Blade{{lock,y-25},{lock,y-243}},51.f);
        else if(move==Area)
            emit(Blade{{lock-207,y-55},{lock+207,y-55}},57.f);
        else if(move==Vault)
            emit(Blade{{x+face*169,y-27},{x+face*268,y-28}},56.f);
        else
            emit(Blade{{x+face*81,y-115},{x+face*(move==Rush?243:262),y-(move==Rush?106:173)}},42.f);
    }
    int step(const Motion &m) {
        using namespace Forgotten;
        ++clockTicks;
        clock+=dt;
        if(saveRetry)--saveRetry;
        if(state==Gone)return 0;
        if(waiting) {
            if(m.x<884)return 0;
            waiting=false;
            face=m.x<x?-1:1;
        }
        if(shotLife) {
            shotOld=shot;
            shot={shot.x+velocity.x*dt,shot.y+velocity.y*dt};
            if(shot.x<28||shot.x>2732||shot.y>y-18||!m.clearLine(shotOld.x,shotOld.y,shot.x,shot.y))shotLife=0;
            else --shotLife;
        }
        const int prev=age++;
        if(recoil)--recoil;
        if(staggerCooldown)--staggerCooldown;
        float dx=m.x-x, d=fabsf(dx);
        switch(state) {
        case Arrival: {
            int speed=shortIntro?4:1;
            if(introAge()>=intro)enter(Stalk);
            else if(prev*speed<entry3&&introAge()>=entry3)return Toll;
            break;
        }
        case Stalk: {
            if(d>28)face=dx<0?-1:1;
            const Move upcoming=(second ? (count%3==0?Spires:count%3==1?Missile:Area) :
                                 (count%3==0?Rush:count%3==1?Vault:Reap));
            const float preferred=upcoming==Rush?470:upcoming==Missile?595:upcoming==Spires?650:upcoming==Area?460:245;
            walking=d>preferred;
            if(walking) {
                const float next=limit(x+face*(second?3.55f:2.68f),235,2525);
                if(next!=x) ++gait;
                else walking=false;
                x=next;
            } else gait=0;
            if(!shotLife&&!walking&&age>=(second?21:29)) {plan(m);return Grind;}
            break;
        }
        case Tell:
            if(age>=attackClip().active) {
                enter(Strike);
                if(move==Missile) {
                    shot=shotOld={x+155*face,y-154};
                    velocity={face*852.f,limit((m.y-136-shot.y)*1.42f,-245,190)};
                    shotLife=110;
                }
                return Impact;
            }
            break;
        case Strike:
            if(move==Rush)x=mix(from,dest,Motion::ease(age/22.f));
            if(age>=attackClip().recover-attackClip().active)enter(Rest);
            break;
        case Rest:
            if(age>=attackClip().ends[attackClip().n-1]-attackClip().recover)enter(Stalk);
            break;
        case Fracture:
            if(age>=change){second=true;count=0;enter(Stalk);}
            else if(age==phase_change1)return Ignite;
            break;
        case Fall:
            if(age>=ending)enter(Gone);
            else if(age==victory1)return Farewell;
            else if(age==victory3)return Toll;
            break;
        case Hurt:
            if(age>=clip().ends[clip().n-1])enter(Stalk);
            break;
        case Gone:break;
        }
        return 0;
    }
    unsigned clockTicks=0;
};
