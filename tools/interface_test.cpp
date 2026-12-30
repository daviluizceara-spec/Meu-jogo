#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../menus.h"
#include <cassert>
#include <chrono>
static Room screen;
static Sound audio;
static Journey j;
static Motion m;
static Combat c;
static Preferences prefs;
static unsigned pixels[width * height];
static void save(const char *name) {
    auto f = fopen(name, "wb");
    assert(f && fwrite(pixels, 1, sizeof pixels, f) == sizeof pixels);
    fclose(f);
}
static void checkInput() {
    assert(!SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_VIDEO));
    Controls keys;
    keys.modal = true;
    int id = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, SDL_CONTROLLER_AXIS_MAX,
                                       SDL_CONTROLLER_BUTTON_MAX, 0);
    assert(id >= 0);
    auto pad = SDL_JoystickOpen(id);
    assert(pad);
    bool show = false, done = false;
    Menus nav(true, false);
    auto poll = [&]() {
        auto input = keys.poll(show, done, &c.lab);
        assert(!input.jump && !input.hurt && !input.tap && !done && !keys.use && keys.request == Cut::None);
        return nav.input(keys.talk, keys.horizontal, false, false, prefs, j.journal, audio);
    };
    auto press = [&](SDL_GameControllerButton button) {
        SDL_JoystickSetVirtualButton(pad, button, 1);
        auto res = poll();
        assert(poll() == Menus::Stay);
        SDL_JoystickSetVirtualButton(pad, button, 0);
        poll();
        return res;
    };
    poll();
    assert(nav.row == 1 && keys.pad);
    auto down = SDL_CONTROLLER_BUTTON_DPAD_DOWN, ok = SDL_CONTROLLER_BUTTON_A, back = SDL_CONTROLLER_BUTTON_B;
    auto readSave = [](const char *name) {
        auto f = fopen(name,"rb");
        assert(f);
        std::string bytes;
        for (int ch; (ch=fgetc(f))!=EOF;) bytes.push_back(char(ch));
        assert(!ferror(f) && !fclose(f));
        return bytes;
    };
    auto latest = readSave(j.journal.current.revision & 1 ?
                           "build/test-save/mundo-1.sav" : "build/test-save/mundo-0.sav");
    assert(press(ok) == Menus::New);
    press(down);
    assert(nav.row==3); // Without a save, skip both unavailable entries.
    press(ok);
    assert(nav.page == Menus::SettingsPage);
    press(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
    assert(prefs.gain[0] == 95);
    press(down);
    press(down);
    press(down);
    press(ok);
    assert(!prefs.captions);
    press(down);
    assert(nav.row==Menus::motionRow);
    press(ok);
    assert(prefs.reduceMotion);
    press(down);
    assert(nav.row==Menus::effectsRow);
    press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    assert(prefs.effectMode==1);
    press(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
    assert(prefs.effectMode==0);
    press(down);
    press(ok);
    assert(nav.page == Menus::Guide);
    press(back);
    press(back);
    assert(nav.page == Menus::Home);
    Preferences check;
    assert(check.store(j.journal, false) && !check.captions && check.gain[0] == 95 && check.reduceMotion);
    press(down);
    press(ok);
    assert(nav.page == Menus::Credits);
    press(back);
    nav = Menus(true,true);
    press(down);
    press(down);
    press(ok);
    assert(nav.page==Menus::Load);
    assert(press(ok)==Menus::LoadSaved);
    assert(j.journal.current.valid() && j.journal.current.region()==Ruins::Ferry);
    press(back);
    assert(nav.page==Menus::Home && nav.row==2);
    nav = Menus(false, true);
    press(down);
    press(ok);
    assert(nav.page == Menus::Map);
    press(ok);
    press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    assert(nav.zoom==1 && nav.panX==1);
    press(ok);
    assert(nav.zoom==2 && nav.panX==0);
    press(back);
    press(down);
    press(ok);
    assert(nav.page==Menus::Relics && nav.relicCount()==0);
    press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    assert(nav.category==1);
    press(back);
    press(down);
    press(ok);
    assert(nav.page==Menus::Skills && nav.row==0);
    press(SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    assert(nav.row==1);
    press(back);
    press(down);
    press(ok);
    assert(nav.page==Menus::Diary);
    assert(press(ok)==Menus::Stay && nav.entry==0);
    press(back);
    assert(nav.entry<0 && nav.page==Menus::Diary);
    press(down);
    assert(nav.row==1);
    press(back);
    press(down);
    press(ok);
    assert(nav.page==Menus::SettingsPage);
    for(int i=0;i<=Menus::guideRow;++i)press(down);
    assert(press(ok)==Menus::Replay);
    press(back);
    press(down);
    press(ok);
    assert(nav.page==Menus::Home);
    press(down);
    press(ok);
    assert(nav.page == Menus::Confirm);
    press(ok);
    assert(nav.page == Menus::Home && j.journal.current.region() == Ruins::Ferry);
    press(ok);
    press(down);
    j.journal.available = false;
    press(ok);
    assert(nav.failed && j.journal.current.region() == Ruins::Ferry);
    j.journal.available = true;
    assert(press(ok) == Menus::New && j.journal.current.region() == 0 && !j.journal.current.story());
    assert(readSave("build/test-save/antes-do-reinicio.mundo") == latest);
    assert(check.store(j.journal, false) && check.gain[0] == 95);
    SDL_JoystickClose(pad);
    SDL_JoystickDetachVirtual(id);
    puts("SDL virtual pad: hold, settings, control guide, credits, pause, map, journal, replay, return, "
         "cancel, failed restart, backup and reset OK");
}
static void checkMixer() {
    assert(audio.load());
    int16_t samples[2048];
    auto heard = [&]() {
        audio.mixFrames(samples, 1024);
        for (auto v : samples)
            if (v)
                return true;
        return false;
    };
    Motion m;
    Journey game;
    Combat c;
    game.enter(c,m,Ruins::Spring,288,1456,true);
    audio.update(m,c,game);
    audio.volumes(100,100,0);
    for(int i=0;i<48;++i)
        heard();
    assert(heard());
    audio.volumes(100,0,0);
    heard();
    assert(!heard());
    audio.volumes(100,0,100);
    audio.interfaceCue(true,true);
    assert(heard());
    audio.volumes(0,100,100);
    heard();
    assert(!heard());
    audio.film = &audio;
    audio.readFilm = [](void *, int16_t *dst, int n) { std::fill_n(dst, n * 2, 500); };
    assert(!heard());
    audio.volumes(50,0,0);
    assert(heard() && samples[0]==250);
    puts("Music, effects, master and cinematic master gain OK");
}
int main(int argc,char **argv) {
    if(argc==2 && !strcmp(argv[1],"audio")){
        checkMixer();
        return 0;
    }
    using namespace Ruins;
    assert(world().load(nullptr));
    const char *dir = "build/test-save";
    remove("build/test-save/mundo-0.sav");
    remove("build/test-save/mundo-1.sav");
    auto &journal = j.journal;
    assert(journal.open(dir));
    auto bad = fopen("build/test-save/mundo-0.sav","wb");
    assert(bad);
    fputs("incompatible record", bad);
    assert(!fclose(bad));
    assert(journal.open(dir) && !journal.current.revision);
    j.visits = journal.visited = {Bell, Spring};
    assert(journal.commit(Bell, Ferry, 515) && journal.open(dir));
    assert(journal.current.visited.size() == 2 && journal.current.story() == 515);
    checkInput();
    checkMixer();
    auto start = std::chrono::steady_clock::now();
    assert(Interface::kit().load());
    printf("UI load %.2f ms\n",
           std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    assert(screen.init("assets/motion.bin"));
    j.enter(c, m, Spring, 288, 1456, true);
    for (int maximum : {5, 6, 8}) {
        for (int energy = 0; energy <= 6; energy++)
            for (int health = 0; health <= maximum; health++) {
                c.life.reset(maximum);
                c.life.hp = health;
                c.life.energy = energy;
                screen.hud.draw({pixels, 0, 0, 1}, c.life);
            }
    }
    auto elapsedMs=[](std::chrono::steady_clock::time_point start){
        return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    };
    screen.explore(pixels,m,c,j);
    start=std::chrono::steady_clock::now();
    for(int i=0;i<120;i++)screen.hud.draw({pixels,0,0,1},c.life,true,&m,true);
    printf("HUD draw avg %.3f ms (headless)\n",elapsedMs(start)/120);
    Menus perf(true,true);
    start=std::chrono::steady_clock::now();
    for(int i=0;i<60;i++){
        Interface::kit().paintTitle(pixels);
        perf.draw(pixels,j,m,screen.npcs,prefs,true);
    }
    printf("Title composition avg %.3f ms; resident menu backgrounds %zu bytes\n",elapsedMs(start)/60,
           (Interface::kit().background[0].size()+Interface::kit().background[1].size())*sizeof(unsigned));
    auto menuImage=[&](Menus::Page page,const char *path,bool title=false){
        Menus nav(title,true);
        nav.open(page,page==Menus::Home?1:0);
        nav.listRelics(j.journal);
        if(page==Menus::Home)Interface::kit().paintTitle(pixels);
        else screen.explore(pixels,m,c,j);
        nav.draw(pixels,j,m,screen.npcs,prefs,true);
        save(path);
    };
    c.life.reset(5);
    assert(j.journal.commit(Spring,0));
    menuImage(Menus::Home,"title.bgra",true);
    menuImage(Menus::Pause,"pause.bgra");
    menuImage(Menus::SettingsPage,"settings.bgra",true);
    menuImage(Menus::Diary,"journal.bgra");
    menuImage(Menus::Skills,"abilities.bgra");
    menuImage(Menus::Load,"saves.bgra",true);
    assert(j.journal.commit(Spring,Ferry|Glass|Feather));
    menuImage(Menus::Relics,"inventory.bgra");
    c.life.reset(8);
    c.life.hp = 0;
    c.life.fallen = 99;
    screen.explore(pixels, m, c, j);
    save("death.bgra");
    j.enter(c, m, Spring, 288, 1456, true);
    c.life.hp = 6;
    c.life.energy = 5;
    screen.explore(pixels, m, c, j);
    save("full.bgra");
    j.book.npc=0;
    j.book.node=0;
    j.book.age=30;
    screen.explore(pixels,m,c,j);
    save("dialogue.bgra");
    j.book.close();
    j.banner=144;
    screen.explore(pixels,m,c,j);
    save("region.bgra");
    j.flags = Limit - 1;
    j.visits = std::set<int>(world().rooms.begin(),world().rooms.end());
    Menus menu(false, true, true);
    menu.draw(pixels, j, m, screen.npcs, prefs, true);
    save("map.bgra");
    j.enter(c, m, Shrine, 928, 1184, true, true);
    auto &b = c.boss;
    b.state = Guardian::Tell;
    b.age = 10;
    b.hp = 10;
    screen.explore(pixels, m, c, j);
    save("chefe.bgra");
    b.second = true;
    b.hp = 5;
    screen.explore(pixels, m, c, j);
    save("fase2.bgra");
    b.state = Guardian::Fall;
    b.age = 236;
    screen.explore(pixels, m, c, j);
    save("vitoria.bgra");
    puts("HUD 5/6/8 HP, 0..6 Lume, map, defeat and both phases rendered");
}
