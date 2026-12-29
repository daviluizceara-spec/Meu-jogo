#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../menus.h"
#include "ruins_route.h"
#include <cassert>
#include <cstdio>

static SurfaceGraph graphs[Ruins::Count];

static void inputGates() {
    Journey game;
    Combat combat;
    Motion hero;
    auto start = level(Spring).find(Start);
    game.enter(combat,hero,Spring,start->x,start->y,true);
    assert(hero.powers == 0 && combat.life.reserve == 4 && combat.life.hp == 5);
    game.step(combat,hero,{1,false,false,true},Cut::Up,false);
    assert(!hero.started && !hero.dashBuffer && combat.action.kind == Cut::Across && combat.action.tick == 1);
    game.step(combat,hero,{1,true,true},Cut::None,false);
    assert(hero.launches == 1 && hero.vy < 0);
    game.enter(combat,hero,Spring,start->x,start->y,true);
    combat.life.hp--;
    for (int t=0;t<Vitality::duration;++t)
        game.step(combat,hero,{0,false,false,false,false,true},Cut::None,false);
    assert(combat.life.hp == 5 && combat.life.energy == 0);

    Motion wall;
    wall.x = 47; wall.y = 720; wall.vy = 440; wall.grounded = false; wall.grace = 0;
    wall.powers = 0;
    wall.step({-1,false,false});
    assert(!wall.wall && wall.vy > 185);
    wall.step({-1,true,true});
    assert(!wall.kicked);
    wall.powers = Abilities::Wall;
    wall.buffer = 0;
    wall.step({-1,false,false});
    assert(wall.wall == -1 && wall.vy <= 185);
    wall.step({-1,true,true});
    assert(wall.kicked && wall.vx > 0);

    const auto *pass = level(Steps).find(Exit,10);
    assert(pass && pass->open(0));
    assert(!Crossing::available(*pass,0,Steps,0));
    assert(Crossing::available(*pass,0,Steps,Abilities::Dash));
    assert(Crossing::available(*level(Vigil).find(Exit,10),0,Vigil,0));

    game.enter(combat,hero,Steps,pass->x-145,pass->y,true);
    for (int i=0;i<130;++i) {
        game.step(combat,hero,{1},Cut::None,false);
        assert(hero.site == Steps && hero.x < hero.mapW && !game.leaving);
    }

    game.enter(combat,hero,Spring,start->x,start->y,true);
    combat.lab.cursor=12;
    combat.lab.change(1);
    game.step(combat,hero,{1,false,false,true},Cut::Up,false);
    assert(hero.knows(Abilities::moves) && hero.started);
    assert(game.learned == 0 && game.journal.current.powers() == 0);
    combat.lab.change(-1);
    game.step(combat,hero,{},Cut::None,false);
    assert(!hero.powers);
    puts("Fresh save: base movement/jump/cut/healing, locked dash and wall, one-way ability gate, transient debug powers");
}

static void pogo() {
    for (bool unlocked : {false,true}) {
        Motion hero;
        Combat combat;
        hero.site=Steps; hero.x=680; hero.y=560; hero.vy=170;
        hero.grounded=false; hero.grace=0; hero.air=1;
        hero.powers=Abilities::Vertical | (unlocked ? unsigned(Abilities::Pogo) : 0u);
        for (auto &t : combat.targets) t.x=-1000;
        for (int i=0;i<24;++i) combat.step(hero,{},i==12 ? Cut::Down : Cut::None);
        Motion predicted=hero;
        Combat spare=combat;
        spare.step(predicted,{},Cut::None);
        const auto tip=spare.blade.tip;
        assert(tip.y >= predicted.y-Attacks::pogoContactMargin);
        combat.targets[0]={tip.x,tip.y};
        combat.step(hero,{},Cut::None);
        assert(combat.targets[0].hits == 1);
        assert(unlocked ? hero.vy == -Attacks::pogoSpeed && combat.action.rebound == 1
                        : hero.vy > 0 && combat.action.rebound == 0);
        for (int i=0;i<32;++i) combat.step(hero,{},Cut::None);
        assert(combat.targets[0].hits == 1);
    }
    puts("Downward hit remains valid when pogo is locked; unlocked rebound fires once");
}

static void saveAndCharms(const char *dir) {
    Journal journal;
    assert(journal.open(dir));
    Journal::Record v15;
    v15.format = 0x15555000 | (1 << Archive) | (1 << Spring);
    v15.revision = journal.current.revision+1;
    v15.rest = Spring;
    v15.flags = (1u << 26) | Glass | Echo | Feather;
    v15.check = v15.sum();
    assert(journal.transfer(v15,v15.revision&1,true));

    Journey game;
    Combat combat;
    Motion hero;
    game.begin(combat,hero,dir);
    assert(game.journal.current.story() == (1u << 13));
    assert(game.visits == ((1 << Archive) | (1 << Spring)));
    assert(hero.knows(Abilities::Dash | Abilities::Vertical | Abilities::Wall | Abilities::Pogo));
    assert(combat.life.maximum == 6 && combat.life.reserve == 6 && combat.life.quick);

    auto sound = new Sound;
    Preferences prefs;
    Menus nav(false,true);
    nav.page = Menus::Relics;
    nav.listRelics(game.journal);
    int glass = 0;
    while (nav.relic(glass) && nav.relic(glass)->power != Abilities::Glass) ++glass;
    assert(nav.relic(glass));
    nav.row = glass;
    Tale::Command confirm{};
    confirm.confirm = true;
    assert(nav.input(confirm,0,false,false,prefs,game.journal,*sound) == Menus::Stay);
    assert(!nav.failed && game.journal.current.progression() && game.journal.current.inactive() == 2);
    game.enterSaved(combat,hero);
    assert(!combat.life.quick && hero.knows(Abilities::Echo));
    Journal again;
    assert(again.open(dir) && again.current.inactive() == 2 && again.current.story() == (1u << 13));
    assert(again.restart() && again.current.inactive() == 0 && again.current.powers() == 0);
    delete sound;
    puts("Migrated v15 record with story, rooms, equipment, feathers and Lume; restart clears new ownership");
}

static void trueDiscovery(const char *dir, const char *image) {
    assert(SDL_Init(0) == 0);
    graphs[Spring].build(level(Spring),0);
    Expedition fresh(graphs,dir);
    assert(!fresh.m.powers);
    fresh.discover(Abilities::Dash);
    assert(fresh.m.knows(Abilities::Dash) && !fresh.m.knows(Abilities::Vertical));
    assert(fresh.j.discovery > 0 && fresh.j.revealed == Abilities::Dash);
    for (int i=0;i<67;++i) fresh.tick();
    if (image) {
        auto scene = new Room;
        static unsigned pixels[width*height];
        assert(scene->init("assets/motion.bin"));
        scene->explore(pixels,fresh.m,fresh.c,fresh.j);
        auto file = fopen(image,"wb");
        assert(file);
        fprintf(file,"P6\n%d %d\n255\n",width/2,height/2);
        for (int y=0;y<height;y+=2)
            for (int x=0;x<width;x+=2) {
                auto pixel = pixels[y*width+x];
                unsigned char rgb[] = {static_cast<unsigned char>(pixel>>16),
                                       static_cast<unsigned char>(pixel>>8),
                                       static_cast<unsigned char>(pixel)};
                fwrite(rgb,1,sizeof(rgb),file);
            }
        fclose(file);
        delete scene;
    }
    fresh.tick({1,false,false,true});
    assert(fresh.m.started);
    Expedition loaded(graphs,dir);
    assert(loaded.m.knows(Abilities::Dash) && !loaded.m.knows(Abilities::Wall | Abilities::Vertical));
    SDL_Quit();
    puts("Pure basic movement reaches the Nascente discovery; dash works on first input and persists on reload");
}
int main(int argc,char **argv) {
    assert(argc>=3 && world().load(nullptr));
    assert(!Abilities::resolve(Abilities::Pogo));
    assert(Abilities::resolve(Abilities::Pogo | Abilities::Vertical) & Abilities::Pogo);
    inputGates();
    pogo();
    saveAndCharms(argv[1]);
    trueDiscovery(argv[2],argc>3?argv[3]:nullptr);
}
