// Gameplay replay with raw BGRA output at 60 Hz, cropped from the live framebuffer.
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "../controls.h"
#include "../sound.h"
#include <cassert>
#include <chrono>
#include <cstdio>

static Room scene;
static unsigned frame[width * height];
static constexpr int cropW=720, cropH=450;
static int frames=0;
static void shot(const Motion &m) {
    float cameraX = m.cam, cameraY = m.camY;
    if (m.site < 0) {
        cameraX=-148+(m.cam+148)*(room+296-width/Room::zoom)/(room+296-width);
        cameraY=m.camY*.78f-315;
    }
    int x=int(limit((m.x-cameraX)*Room::zoom-cropW/2,0,width-cropW));
    int y=int(limit((m.y-cameraY-133)*Room::zoom-cropH/2,0,height-cropH));
    for(int j=y;j<y+cropH;++j)
        assert(fwrite(frame+j*width+x,4,cropW,stdout)==cropW);
    ++frames;
}

#ifndef PRE142
static void controls() {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
    bool overlay=false, done=false;
    Controls keys;
    Settings settings;
    SDL_Event key{};
    key.type=SDL_KEYDOWN;
    key.key.keysym.sym=SDLK_j;
    assert(SDL_PushEvent(&key)==1);
    keys.poll(overlay,done,&settings);
    assert(keys.request==Cut::Across);
    keys.poll(overlay,done,&settings);
    assert(keys.request==Cut::None);
#if SDL_VERSION_ATLEAST(2,24,0)
    SDL_VirtualJoystickDesc pad{};
    pad.version=SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    pad.type=SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    pad.naxes=SDL_CONTROLLER_AXIS_MAX;
    pad.nbuttons=SDL_CONTROLLER_BUTTON_MAX;
    pad.vendor_id=0x054c;
    pad.product_id=0x09cc;
    pad.name="DualShock 4 (virtual)";
    int index=SDL_JoystickAttachVirtualEx(&pad);
#else
    int index=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,6,16,1);
#endif
    assert(index>=0);
    auto stick=SDL_JoystickOpen(index);
    assert(stick);
    for (int i=0;i<3;++i) {
        Cut expected=i==0?Cut::Across:i==1?Cut::Up:Cut::Down;
        assert(!SDL_JoystickSetVirtualAxis(stick,SDL_CONTROLLER_AXIS_LEFTY,i==0?0:i==1?-26500:26500));
        assert(!SDL_JoystickSetVirtualButton(stick,SDL_CONTROLLER_BUTTON_X,1));
        keys.poll(overlay,done,&settings);
        assert(keys.request==expected);
        keys.poll(overlay,done,&settings);
        assert(keys.request==Cut::None);
        assert(!SDL_JoystickSetVirtualButton(stick,SDL_CONTROLLER_BUTTON_X,0));
        keys.poll(overlay,done,&settings);
    }
    SDL_JoystickClose(stick);
    assert(!SDL_JoystickDetachVirtual(index));
    fprintf(stderr,"SDL keyboard + virtual DualShock 4. One request per press, all three directions\n");
}
static void buffer() {
    Combat c;
    Motion m;
    for (auto &target:c.targets) target.x=-1000;
    c.step(m,{},Cut::Across);
    assert(c.action.tick==1&&c.swingSerial==1);
    c.freeze=10;
    for (int i=0;i<10;++i) c.step(m,{-.7f},i==0?Cut::Up:Cut::None);
    assert(c.queue==Attacks::inputWindow&&c.action.tick==1&&c.swingSerial==1);
    for (int i=0;i<42;++i) c.step(m,{},Cut::None);
    assert(!c.queue&&c.swingSerial==1);
    c.step(m,{},Cut::Across);
    while(c.action.tick<26)c.step(m,{},Cut::None);
    c.step(m,{-.4f},Cut::Up);
    assert(c.action.kind==Cut::Across);
    c.step(m,{1},Cut::None);
    assert(c.action.kind==Cut::Up&&c.action.direction==-1&&c.swingSerial==3&&c.action.tick==1);
    c.step(m,{0,false,false,true},Cut::None);
    assert(m.burst&&c.action.kind==Cut::None&&c.trail.count==0);
    assert(Attacks::pogoAllowed(-1,true,0)&&!Attacks::pogoAllowed(-1,false,0));
    assert(!Attacks::pogoAllowed(0,true,0xffff));
    assert(Attacks::pogoAllowed(0,false,8,8)&&!Attacks::pogoAllowed(0,false,8,24));
}
#endif

int main(int argc,char **argv) {
    const bool capture=argc>1;
    assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER));
    assert(Ruins::world().load(nullptr)&&scene.init("assets/motion.bin"));
#ifndef PRE142
    if (!capture) {controls();buffer();}
#endif
    FILE *audio = capture ? fopen(argv[1],"wb") : nullptr;
    if (capture) assert(audio);
    Sound sound;
    if (audio) assert(sound.load());
    const char *names[]={"standing","moving","air horizontal","rising","air downward","ground low","pogo","Nascente"};
    using Clock=std::chrono::steady_clock;
    double lab[420]{}, region[60]{};
    int labSamples=0, regionSamples=0;
    for(int id=0;id<8;++id) {
        Combat c;
        Journey j;
        Motion m;
        m.x=680;
        const bool air=id==2||id==4||id==6;
        if (air) {
            m.y=560;m.grounded=false;m.grace=0;m.air=1;m.vy=170;
        }
        if(id==7) {
            auto point=Ruins::level(Ruins::Spring).find(Ruins::Seat);
            j.enter(c,m,Ruins::Spring,point->x+190,point->y,true);
        }
        for (auto &target:c.targets) target.x=-1000;
        if(id<7&&id!=4) {
            float dx=id==6?25:id==3?55:id==1?180:158;
            float dy=id==6?131:id==3?-303:id==2?-114:-128;
            c.targets[0]={m.x+dx,m.y+dy};
        }
        Cut cut=id==3?Cut::Up:id==4||id==5||id==6?Cut::Down:Cut::Across;
        int active=0,foley=0,rebound=0,immediate=0;
        bool firstActive=false;
        for(int t=0;t<126;++t) {
            Input in{};
            if(id==1&&t<45) in.axis=1;
            int contact=c.targets[0].hits;
            bool wasFrozen=c.freeze>0;
            j.step(c,m,in,t==12?cut:Cut::None,false);
            if(t==12) immediate=c.action.tick;
            if(c.action.active()&&!wasFrozen) ++active;
            if(c.sounds&7) ++foley;
            if(c.targets[0].hits!=contact) assert(c.action.active()&&c.flash);
#ifndef PRE142
            if(c.action.rebound==1&&!wasFrozen) {
                assert(m.vy==-Attacks::pogoSpeed&&id==6);
                ++rebound;
            }
            if(c.action.active() && !wasFrozen) {
                // Derive the coordinates directly from the scaled draw joint.
                float scale=Attacks::visualScale(m.site);
                auto p=stance(m,c.action,m.x*c.action.direction/scale,m.y/scale).arm.at(257,296);
                assert(hypotf(c.blade.tip.x-p.x*c.action.direction*scale,c.blade.tip.y-p.y*scale)<.002f);
                if(!firstActive&&id==1) assert(c.action.style()==Attacks::Moving);
                firstActive=true;
            }
#endif
            if (audio) {
                sound.update(m,c,j);
                int16_t pcm[800];
                sound.mixFrames(pcm,400);
                assert(fwrite(pcm,sizeof pcm,1,audio)==1);
            }
            c.sounds=0;
            if(t%2)continue;
            auto start=Clock::now();
            scene.explore(frame,m,c,j);
            auto end=Clock::now();
            if(t>=6) {
                double ms=std::chrono::duration<double,std::milli>(end-start).count();
                if(id<7) lab[labSamples++]=ms; else region[regionSamples++]=ms;
            }
            if(capture)shot(m);
        }
        assert(immediate==1 && foley==1 && active>0 && c.targets[0].hits<=1);
#ifndef PRE142
        assert(rebound==(id==6));
#endif
        fprintf(stderr,"%s | submitted %d | active ticks %d | target contacts %d | rebounds %d\n",
                names[id],immediate,active,c.targets[0].hits,rebound);
    }
    std::sort(lab,lab+labSamples);
    std::sort(region,region+regionSamples);
    fprintf(stderr,"CPU 1920x1080, lab n=%d median %.3f ms p95 %.3f ms, Nascente n=%d median %.3f ms p95 %.3f ms, video %d frames\n",
            labSamples,lab[labSamples/2],lab[int(labSamples*.95f)],
            regionSamples,region[regionSamples/2],region[int(regionSamples*.95f)],frames);
    if (audio) assert(!fclose(audio));
    scene.gallery.join();
    SDL_Quit();
}
