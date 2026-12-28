#include "../ldtk.h"
#include "../room.h"
#include <cassert>
#include <cstdio>
static Room scene;
static unsigned frame[width*height],reference[width*height];
int main(){
    using namespace Ruins;
    assert(world().load(nullptr)&&scene.init("assets/motion.bin"));
    auto &s=scene.lighting;
    auto &cfg=s.cfg;
    assert(cfg.quality==2&&cfg.lights.size()>=20);
    Light::Config bad;
    assert(!bad.parse("quality 4\n"));
    assert(!bad.parse("point 0 0 0 -10 ffffff 1 1 0\n"));
    Motion m; Combat c; Journey j;
    j.enter(c,m,Spring,288,1456,true);
    m.time=1.25f;
    const auto original=cfg;
    auto draw=[&](){scene.explore(frame,m,c,j);};
    draw();
    assert(s.visible>0 && s.visible<int(cfg.lights.size()));
    printf("%d sources in view, %dx%d grid\n",s.visible,s.cols,s.rows);
    memcpy(reference,frame,sizeof frame);
    auto check=[&](const char *name){
        s.last=-1;
        draw();
        int changed=0;
        for(int i=0;i<width*height;i++){
            assert((frame[i]>>24)==255);
            if(frame[i]!=reference[i])changed++;
        }
        printf("%s: %d changed pixels\n",name,changed);
        assert(changed>0);
        cfg=original;
    };
    cfg.rooms[0].far=0xffffff;check("parallax");
    cfg.rooms[0].ground=0xffffff;check("gameplay");
    cfg.rooms[0].near=0xffffff;check("foreground");
    cfg.lights.clear();check("practicals");
    cfg.bounce.power=0;check("moving light");
    cfg.mist=0;check("fog");
    cfg.rays=0;check("shafts");
    cfg.shadow=0;check("shadows");
    cfg.softness=130;check("penumbra");
    cfg.objects.clear();check("prop occlusion");
    cfg.ao=0;check("ambient occlusion");
    cfg.bloom=0;check("bloom");
    cfg.noise=0;check("noise");
    cfg.reflection=0;check("reflections");
    cfg.quality=1;check("low");
    cfg.quality=3;check("high");
    cfg.quality=0;check("off");
    s.last=-1;draw();assert(!memcmp(frame,reference,sizeof frame));
    Ink view{frame,0,468,Room::zoom};
    s.visible=0;s.point({0,9000,1200,350,0xffaaff,.5f,2,1});assert(!s.visible);
    Light::Reflection::draw(cfg,view,Spring,1);
    memcpy(reference,frame,sizeof frame);
    draw();Light::Reflection::draw(cfg,view,Spring,2);
    assert(memcmp(frame,reference,sizeof frame));
    memcpy(reference,frame,sizeof frame);
    Light::Reflection::draw(cfg,view,Archive,1);
    assert(!memcmp(frame,reference,sizeof frame));
    j.fade=12;draw();assert(s.fade==.5f);
    puts("Repeatability, culling, ripple motion, dry room and transition OK");
}
