#include "../animation_continuity.hpp"
#include <cassert>
#include <iostream>
using namespace TravessiaAnim;
int main(){
    const float t=slope(1.f,2.f,1.f,1.f);
    assert(t>0.f && t<2.f);
    assert(slope(-1.f,2.f,1.f,1.f)==0.f);
    assert(cubic(0,1,0,t,1,0)==0);
    assert(cubic(0,1,0,t,1,1)==1);
    assert(cubic(1,3,t,0,1,0)==1);
    float last=0;
    for(int i=0;i<=200;++i){
        float x=cubic(0,1,0,t,1,i/200.f);
        assert(x>=last-1e-6f && x>=0 && x<=1);
        last=x;
    }
    const float h=.001f;
    float dl=(1-cubic(0,1,0,t,1,1-h))/h,dr=(cubic(1,3,t,0,1,h)-1)/h;
    assert(std::fabs(dl-dr)<.025f);
    for(int i=0;i<1000;++i){
        float p=i/1000.f; auto g=gait(p,65,41);
        assert(std::isfinite(g.offset)&&std::isfinite(g.lift)&&g.lift>=0);
        if(g.support)assert(g.lift==0);
        assert(std::fabs(npcRowShift(.2f,1.f,p*20,5))<1e-6);
    }
    assert(std::fabs(gait(0,65,41).offset-gait(.99999f,65,41).offset)<.01f);
    assert(std::fabs(gait(.58f,65,41).offset-gait(.57999f,65,41).offset)<.01f);
    assert(std::fabs(gait(0,0,0).offset)<1e-6);
    assert(std::fabs(npcRowShift(.2f,.5f,4.f,0.f))<1e-6f);
    std::cout<<"OK: interpolacao monotona, tangentes C1, contato, emenda de ciclo, base NPC fixa.\n";
}
