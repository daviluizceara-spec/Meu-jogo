// Render replays with the production room renderer and original game cues.
// stdout: 960x540 BGRA at 30 Hz. The second argument selects the raw audio file.
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "../menus.h"
#include "duel_route.h"
#include "pair_route.h"
#include "ruins_route.h"
#include <cassert>
#include <chrono>

static Room scene;
static Sound sound;
static Journey practice;
static unsigned pixels[width * height], row[width / 2];
static FILE *pcm;
static unsigned ticks = 0;
static double renderMs = 0;

static void writeFrame(){
    for (int y=0;y<height;y+=2) {
        for (int x=0;x<width;x+=2)row[x/2]=pixels[y*width+x];
        assert(fwrite(row,sizeof *row,width/2,stdout)==width/2);
    }
}
static void menuTour(){
    Motion m; Combat c; Journey j; Preferences prefs;
    j.enter(c,m,Ruins::Spring,288,1456,true);
    Menus nav(true,false);
    UiPolish::Dissolve transition;
    std::vector<unsigned> world;
    scene.explore(pixels,m,c,j);
    Interface::Kit::captureHalf(pixels,world);
    nav.enterVisuals(false);
    for(int f=0;f<280;++f){
        auto last=nav.page;
        int lastRow=nav.row;
        Tale::Command input{};
        if(f==42||f==55||f==138||f==173||f==208)input.down=true;
        if(f==67||f==148||f==183||f==218)input.confirm=true;
        if(f==97||f==167||f==202||f==237)input.back=true;
        if(f==119){nav.root=Menus::Pause;nav.open(Menus::Pause);}
        nav.input(input,0,false,false,prefs,j.journal,sound);
        if(f && last!=nav.page){
            transition.begin(pixels,false);
            sound.menuCue(input.back?Sound::MenuCue::Close:Sound::MenuCue::Confirm);
        }else if(lastRow!=nav.row)sound.menuCue(Sound::MenuCue::Focus);
        nav.retargetVisuals(last,lastRow,false);
        nav.advanceVisuals(1000./30,false);
        transition.opacity.advance(1000./30);
        if(nav.page==Menus::Pause)Interface::Kit::paintHalf(pixels,world);
        nav.draw(pixels,j,m,scene.npcs,prefs,false);
        transition.draw(pixels);
        writeFrame();
        int16_t data[3200];
        sound.mixFrames(data,1600);
        assert(fwrite(data,sizeof *data,3200,pcm)==3200);
    }
    ticks=280*4;
}
static void frame(const Motion &m, const Combat &c, const Journey *j = nullptr, bool playCues = true) {
    Combat cues=c;
    if (!playCues)
        cues.sounds=0;
    sound.update(m,cues,j?*j:practice);
    int16_t data[800];
    sound.mixFrames(data, 400);
    assert(fwrite(data, sizeof *data, 800, pcm) == 800);
    if (ticks++ % 4)
        return;
    auto start = std::chrono::steady_clock::now();
    if (j)
        scene.explore(pixels, m, c, *j, 1000. / 30);
    else
        scene.draw(pixels, m, &c);
    renderMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    writeFrame();
}

static void campaign(const char *save, const char *mode) {
    static SurfaceGraph graph[Count];
    for (int i = 0; i < Count; ++i)
        graph[i].build(level(i));
    Expedition game(graph, save);
    assert(!game.m.powers);
    if (!strcmp(mode,"route"))
        game.observe = [](const Expedition &e) {
            frame(e.m,e.c,&e.j,e.ticks%2==0);
        };
    game.discover(Abilities::Dash);
    if (!strcmp(mode,"route")) {
        game.cross(2);
        for(int i=0;i<380;++i)
            game.tick({i<150?1.f:0.f,i>=95&&i<130,false});
        return;
    }
    if (!strcmp(mode,"canal")) {
        game.cross(2);
        game.secret(Crystal);
        game.use(Font);
        game.observe = [](const Expedition &e) {
            if (e.m.site == Canal && (e.m.x > 2550 || ticks))
                frame(e.m, e.c, &e.j, e.ticks % 2 == 0);
        };
        game.cross(6);
        assert(ticks && game.m.site == Steps);
        return;
    }
    game.cross(1);
    game.cross(3);
    game.use(Objective);
    game.cross(4);
    game.cross(11);
    game.observe = [](const Expedition &e) {
        if (e.m.sanctum)
            frame(e.m, e.c, &e.j, e.ticks % 2 == 0);
    };
    game.boss();
    assert(game.j.flags & Victory);
}
static void lab(bool pair) {
    Combat c;
    Motion m;
    c.restart(m, true, pair);
    for (int k = 0; k < (pair ? pairFrames : 678); ++k) {
        Cut cut = Cut::None;
        Input in = pair ? pairRoute(k, cut) : duelRoute(k, cut);
        for (int sub = 0; sub < 2; ++sub) {
            c.step(m, in, sub ? Cut::None : cut);
            frame(m, c);
            c.sounds = 0;
            in.dash = in.hurt = false;
        }
    }
    assert(c.cleared() && c.life.alive());
}
int main(int argc, char **argv) {
    assert(argc == 3 || argc == 4);
    assert(world().load(nullptr) && scene.init("assets/motion.bin") && sound.load());
    pcm = fopen(argv[2], "wb");
    assert(pcm);
    if (argc == 4)
        campaign(argv[3], argv[1]);
    else if(!strcmp(argv[1],"ui"))menuTour();
    else lab(!strcmp(argv[1], "pair"));
    fclose(pcm);
    fprintf(stderr, "Frames=%u, native draw mean %.3f ms/frame\n", (ticks + 3) / 4, renderMs / ((ticks + 3) / 4));
}
