#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>

static Room scene;
static unsigned frame[width*height];
static const int views[][3]={{0,288,1456},{3,2032,1728},{6,2112,2128},{4,1576,2080},{9,1760,1184}};

static void checkCurve(){
    Grading::Settings cfg;
    assert(cfg.parse("enabled 0\n")&&!cfg.enabled);
    assert(!cfg.parse("enabled 3\n"));
    assert(!cfg.parse("room 10 mineral\n"));
    assert(!cfg.parse("room 0 missing\n"));
    Grading::Profile p;
    Grading::Curve identity;
    identity.build(p);
    assert(identity.pixel(0x6a8e76c2)==0x6a8e76c2);
    auto check=[&](float Grading::Profile::*field,float v){
        auto other=p;
        other.*field=v;
        Grading::Curve curve;
        curve.build(other);
        assert(curve.pixel(0x6a8e76c2)!=identity.pixel(0x6a8e76c2));
    };
    check(&Grading::Profile::exposure,.3f);
    check(&Grading::Profile::contrast,1.25f);
    check(&Grading::Profile::saturation,.6f);
    check(&Grading::Profile::temperature,.6f);
    check(&Grading::Profile::tint,.7f);
    check(&Grading::Profile::gamma,1.25f);
    for(auto channel:{&Grading::Profile::shadows,&Grading::Profile::mids,&Grading::Profile::highlights}){
        auto other=p;
        other.*channel=0xa07090;
        Grading::Curve curve;
        curve.build(other);
        assert(curve.pixel(0xff444444)!=identity.pixel(0xff444444));
    }
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
    auto verify=[](const Grading::Curve &curve){
        for(unsigned i=0;i<4096;i++){
            unsigned src[]={i*6830291u,~(i*1481533u),i*2513591u,0xff000000u+i};
            unsigned dst[4];
            auto pixels=_mm_loadu_si128(reinterpret_cast<__m128i*>(src));
            _mm_storeu_si128(reinterpret_cast<__m128i*>(dst),curve.four(pixels,curve.factor()));
            for(int k=0;k<4;k++)assert(dst[k]==curve.pixel(src[k]));
        }
    };
    for(float sat:{0.f,.8f,1.f,1.4f}){
        p.saturation=sat; p.gamma=1.22f;
        identity.build(p);
        verify(identity);
    }
#endif
    auto &state=scene.grading;
    assert(state.settings.enabled);
    assert(state.select(Ruins::Spring,0,24,false)==state.rooms+Ruins::Spring);
    assert(state.select(Ruins::Spring,12,24,true)==state.rooms+Ruins::Spring);
    const auto *curve=state.select(Ruins::Steps,12,24,false);
    assert(curve==&state.active&&state.weight==128);
    assert(curve->pixel(0xff808080)!=state.rooms[Ruins::Spring].pixel(0xff808080));
    assert(curve->pixel(0xff808080)!=state.rooms[Ruins::Steps].pixel(0xff808080));
    assert(state.select(Ruins::Steps,0,24,false)==state.rooms+Ruins::Steps);
    state.settings.enabled=false;
    assert(!state.select(Ruins::Steps,0,24,false));
    state.settings.enabled=true;
    puts("Profile validation, nine controls, four saturation levels, scalar/SSE and room transition OK");
}

int main(int argc,char **argv){
    assert(Ruins::world().load(nullptr)&&scene.init("assets/motion.bin"));
    checkCurve();
    bool capture=argc>1;
    unsigned id=0;
    for(const auto &p:views){
        Motion m;
        Combat c;
        Journey j;
        j.enter(c,m,p[0],p[1],p[2],true);
        double times[2][120];
        float origin=m.cam;
        for(int mode=0;mode<=1;mode++){
            scene.grading.settings.enabled=mode;
            m.time=1.125f;
            m.cam=origin;
            scene.explore(frame,m,c,j);
            if(capture){
                char path[80];
                snprintf(path,sizeof path,"%s-%u-%d.bgra",argv[1],id,mode);
                auto out=fopen(path,"wb");assert(out);
                assert(fwrite(frame,sizeof frame,1,out)==1);
                assert(!fclose(out));
            }
        }
        // Alternate the order across frames to share timing noise.
        for(int i=0;i<120;i++)for(int k=0;k<2;k++){
            int mode=k^(i%2);
            scene.grading.settings.enabled=mode;
            m.time=1.125f+i/60.f;
            m.cam=origin+(i<60?0:2*(i-60));
            auto start=std::chrono::steady_clock::now();
            scene.explore(frame,m,c,j);
            times[mode][i]=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        }
        printf("room %d",p[0]);
        for(auto &t:times){
            int late=std::count_if(t,t+120,[](double value){return value>1000./60;});
            std::sort(t,t+120);
            printf(" p50 %.2f p95 %.2f late %d/120",t[60],t[114],late);
        }
        putchar('\n'); ++id;
    }
}
