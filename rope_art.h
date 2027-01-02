#pragma once
#include "rope.h"
#include "corda_data.h"
#include "corda_visual.h"
#include "lua_art.h"

namespace Rope {
struct Art {
    CombatFeedback::Atlas::Image images[Count];
    bool load(){
#ifdef PS4
        Data f("/app0/assets/corda.bin");
#else
        Data f("assets/corda.bin");
#endif
        char tag[4];uint32_t count=0;
        if(!f.read(tag,4)||memcmp(tag,"CRD1",4)||!f.read(&count,4)||count!=Count)return false;
        std::vector<char> packed;
        for(auto &a:images)if(!CombatFeedback::Atlas::readImage(f,a,packed,512))return false;
        return !f.remaining();
    }
    void stamp(Ink ink,ArtId id,Point2 at,float w,float angle=0,int face=1,int alpha=256,unsigned tint=0xffffff) const {
        const auto &sprite=images[id];
        CombatFeedback::Atlas::paint(ink,sprite,at,w/sprite.w,angle,face,alpha,tint);
    }
    void world(Ink ink,const Motion &m,const Journey &j) const {
        using namespace Ruins;
        if(m.site<0||m.sanctum)return;
        if(j.markFlashes){
            const int age=26-j.markFlashes;
            const int frame=age<5?0:age<11?1:age<17?2:3;
            stamp(ink,ArtId(faisca_00+frame),j.markPoint,76.f+age*1.25f,0,1,
                  std::min(256,j.markFlashes*20),0xffe5ad);
        }
        const auto &level=Ruins::level(m.site);
        for(int i=0;i<level.n;++i){
            const auto &a=level.points[i];
            const Point2 p{float(a.x),float(a.y)};
            switch(a.kind){
            case RopeGift:
                if(!m.knows(Abilities::Rope))stamp(ink,carretel,{p.x,p.y-35},94);
                break;
            case RopeAnchor:
                stamp(ink,ancora_teto,p,114,0,1,256);
                break;
            case RopePull: {
                const float travel=Motion::ease(j.bridgeAge/72.f);
                stamp(ink,roldana_suporte,{p.x,p.y-126},112);
                stamp(ink,roldana_roda,{p.x,p.y-68},67,travel*5.1f);
                stamp(ink,contrapeso,{p.x+43,p.y-135+travel*99},49);
                stamp(ink,ancora_parede,p,60);
                break;
            }
            case RopeBridge: {
                const float angle=(1-Motion::ease(j.bridgeAge/72.f))*(-.54f);
                stamp(ink,ponte,p,a.w,angle);
                stamp(ink,trava,p,49);
                break;
            }
            case RopeGate: {
                if(j.gateAge<42){
                    const auto &image=images[portao];
                    const int lift=int(a.h*Motion::ease(j.gateAge/42.f));
                    Lua::Art::rectImage(ink,image,a.x-52,a.y-a.h-lift,104,a.h,256);
                }
                break;
            }
            case RopeLoot:
                if(!j.journal.events.count(a.key))stamp(ink,corda_enrolada,{p.x,p.y-36},63);
                break;
            default:break;
            }
        }
    }
    bool actor(Ink ink,const Motion &m,const Line &line,unsigned tint,const HeroAnimation::Player *anim=nullptr) const {
        using namespace travessia::corda;
        if(line.phase==Free || ((line.phase==Release||line.phase==Returning)&&line.age>=13) || m.collapse||m.stun)
            return false;
        const float scale=1.69f;
        const int face=line.end.x<m.x?-1:1;
        V origin={m.x,m.y-180};
        auto local=[&](float x,float y){return V{origin.x+x*scale*face,origin.y+y*scale};};
        const float angle=atan2f((origin.x-line.end.x)*face, fmaxf(50,origin.y-line.end.y));
        auto pose=swing(angle,line.angular*face,m.time);
        if(anim)pose.cloak+=.40f*anim->pose[HeroAnimation::Pose::Hem];
        float blend=1;
        if(line.phase==Casting)blend=.25f+.75f*Motion::ease(line.age/19.f);
        if(line.phase==Release||line.phase==Returning)blend=1-Motion::ease(line.age/18.f);
        if(m.grounded&&line.phase!=Swing){pose.frontThigh*=.28f;pose.backThigh*=.35f;pose.frontShin*=.22f;pose.backShin*=.22f;}
        auto vec=[&](float rad,float length){return V{face*sinf(rad)*scale*length,cosf(rad)*scale*length};};
        auto part=[&](ArtId id,V p,float rotation,unsigned tone){
            const auto &im=images[id];
            stamp(ink,id,{p.x,p.y},im.w*(scale/3),rotation*face,face,256,Grading::modulate(tint,tone));
        };
        auto bone=[&](ArtId id,V a,V b,unsigned shade){
            const float rot=atan2f(-(b.x-a.x)*face,b.y-a.y);
            part(id,a,rot,shade);
        };
        const V hip=origin+vec(pose.torso*blend,31);
        auto leg=[&](V base,float thigh,float shin,unsigned shade){
            const V knee=base+vec(thigh*blend,25),foot=knee+vec(shin*blend,23);
            bone(coxa,base,knee,shade);bone(canela,knee,foot,shade);part(bota,foot,-.10f,shade);
        };
        leg(hip+V{-4.f*face,1},pose.backThigh,pose.backShin,0xa9a0ab);
        const V back=local(-4,2),elbow=back+vec(-.36f+pose.torso,20),other=elbow+vec(.19f,21);
        bone(braco,back,elbow,0xaa9fa8);bone(antebraco,elbow,other,0xaa9fa8);part(mao_aberta,other,-.20f,0xaa9fa8);
        part(manto_painel,local(-4,0),pose.cloak*.44f*blend,0xffffff);
        part(manto_cauda,local(-3,6),pose.cloak*.76f*blend,0xe9dbe5);
        part(bainha,hip+V{-12.f*face,-5},-.30f+pose.torso,0xffffff);
        leg(hip,pose.frontThigh,pose.frontShin,0xffffff);
        part(torso,origin,-pose.torso*blend,0xffffff);
        part(cabeca,local(3,0),pose.head*blend,0xffffff);
        const V shoulder=local(6,3);
        const V target=lerp(local(18,23),V{line.end.x,line.end.y},blend);
        const auto arm=solve(shoulder,target,23*scale,21*scale,float(-face));
        bone(braco,shoulder,arm.elbow,0xffffff);bone(antebraco,arm.elbow,arm.hand,0xffffff);
        const V grip=arm.hand+unit(V{target.x-arm.hand.x,target.y-arm.hand.y})*(2.7f*scale);
        const auto tip=line.tip({grip.x,grip.y});
        const float tension=line.phase==Swing||line.phase==Pulling?1.f:.60f;
        const auto point=curve<28>(grip,{tip.x,tip.y},30,m.time*10,tension);
        const unsigned pieces=unsigned(limit(ceilf(len(V{tip.x,tip.y}-grip)/31.f),1,28));
        for(unsigned i=0;i<pieces;++i) {
            const V a=point[i*28/pieces],b=point[(i+1)*28/pieces],v=b-a;
            const V mid=(a+b)*.5f;
            const float distance=len(v);
            if(distance>.5f)stamp(ink,corda_segmento,{mid.x,mid.y},distance+1.7f,atan2f(v.y,v.x));
        }
        if(line.phase==Casting||line.phase==Returning)stamp(ink,gancho,tip,29);
        if(line.phase==Swing&&line.age<23)stamp(ink,ArtId(int(faisca_00)+std::min(3,line.age/6)),
                                                    line.end,85,0,1,255-line.age*8);
        part(line.phase==Release?mao_aberta:mao_fechada,arm.hand,-.20f,0xffffff);
        return true;
    }
};
}
