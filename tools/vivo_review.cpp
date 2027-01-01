// Camera and audio replay using the C++ gameplay compositor and mixer.
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "../sound.h"
#include <cassert>
#include <chrono>

static Room scene;
static Sound sound;
static unsigned pixels[width*height], reduced[width*height/4];
int main(int argc,char **argv){
    assert(argc==2&&!SDL_Init(0)&&Ruins::world().load(nullptr));
    assert(scene.init("assets/motion.bin")&&Interface::kit().load()&&sound.load());
    using namespace Ruins;
    Combat c; Motion m; Journey j;
    auto pcm=fopen(argv[1],"wb");
    assert(pcm);
    const int pos[][2]={{790,1456},{1230,1664},{2510,1184},{4400,3968},{2330,2080},
                        {970,2496},{2200,2128},{3500,2784},{2900,1152},{745,1184}};
    int peak=0;
    for(int site=0;site<Count;++site){
        j.enter(c,m,site,pos[site][0],pos[site][1],true);
        j.fade=0;
        assert(scene.stream.prime(site,false));
        sound.update(m,c,j);
        assert(sound.habitatNow==Vivo::profile(site));
        if(site!=Spring && site!=Canal)
            assert(sound.world.beds[Audio::Water].target.left==0 &&
                   sound.world.beds[Audio::Water].target.right==0);
        const int startX=m.cam,startY=m.camY;
        for(int i=0;i<126;++i){
            const bool active=i>=28 && i<98;
            Input input{};
            input.axis=active?.51f:0;
            for(int t=0;t<2;++t)j.step(c,m,input,Cut::None,false);
            m.cam=limit(startX+100*sinf(i*.019f),0,m.mapW-Motion::viewW);
            m.camY=limit(startY+38*sinf(i*.023f),0,m.mapH-Motion::viewH);
            scene.explore(pixels,m,c,j);
            sound.update(m,c,j);
            c.sounds=0;
            int16_t audio[1600];
            sound.mixFrames(audio,800);
            for(auto v:audio)peak=std::max(peak,abs(int(v)));
            assert(fwrite(audio,sizeof audio,1,pcm)==1);
            for(int y=0;y<height;y+=2)for(int x=0;x<width;x+=2)
                reduced[(y/2)*(width/2)+x/2]=pixels[y*width+x];
            assert(fwrite(reduced,sizeof reduced,1,stdout)==1);
        }
        const auto before=scene.vivo.clock;
        scene.explore(pixels,m,c,j);
        assert(scene.vivo.clock==before);
    }
    assert(!fclose(pcm) && peak>0 && peak<32767);
    fprintf(stderr,"Ten rooms, one habitat plus one outgoing during crossfade, no water target in dry rooms, paused clock. Mixer peak %d/32767\n",peak);
}
