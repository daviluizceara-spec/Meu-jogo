#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "room.h"
#include "ldtk.h"
#include "controls.h"
#include "sound.h"
#include <new>
#include "cinema.h"
#include "menus.h"
#include "fauna_range.h"
#include "hero_review.h"
#include "simulation_clock.h"
#ifdef PS4
#include <orbis/libkernel.h>
#include "console_frame.h"
#define TRAV_SERIAL_BOOT
#endif
struct Game {
    Sound sound;
    UiPolish::Dissolve menuFade;
    Room room;
    SDL_Window *window = nullptr;
    SDL_Surface *screen = nullptr, *buffer = nullptr;
#ifdef PS4
    ConsoleVideo console;
#endif
    Uint32 windowFlags() const { return window ? SDL_GetWindowFlags(window) : 0u; }
    ~Game() {
        SDL_FreeSurface(buffer);
        if (window)
            SDL_DestroyWindow(window);
    }
    void rect(SDL_Rect box, Uint8 c) { SDL_FillRect(buffer, &box, SDL_MapRGB(buffer->format, c, c, c)); }
    void fps(int value){
        char line[32];snprintf(line,sizeof line,"%d FPS",value);
        Interface::Canvas u{pixels()};
        u.rect(96,194,148,43,0x0e1520,233);
        u.text(Interface::Small,170,224,line,Interface::ivory,2);
    }
    Preferences prefs;
    int platformEffects=-1;
    void applyEffects(){
        if(platformEffects<0)return;
        room.vfx.cfg.quality=prefs.effectMode==2?0:prefs.effectMode==1?std::min(1,platformEffects):platformEffects;
    }
    bool menuDown=false,muteJump=false;
    static constexpr int bytes = width * height * 4;
    unsigned *pixels() { return (unsigned *)buffer->pixels; }
#ifdef _WIN32
    bool preference(int mode = -1) {
        bool full = true;
        char *folder = SDL_GetPrefPath("Travessia", "Greybox");
        if (!folder) return full;
        char path[4096];
        int n = SDL_snprintf(path, sizeof path, "%sfullscreen.txt", folder);
        SDL_free(folder);
        if (n > 0 && n < int(sizeof path)) {
            if (auto file = SDL_RWFromFile(path, mode < 0 ? "rb" : "wb")) {
                char value;
                if (mode < 0)
                    full = SDL_RWread(file, &value, 1, 1) != 1 || value != '0';
                else
                    SDL_RWwrite(file, mode ? "1" : "0", 1, 1);
                SDL_RWclose(file);
            }
        }
        return full;
    }
    void setDisplay(bool full, bool save) {
        if (SDL_SetWindowFullscreen(window, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) == 0) {
            if (save) preference(full);
        }
    }
#endif
    Input poll(Controls &keys, bool &show, bool &done, Settings *lab = nullptr) {
        auto in = keys.poll(show, done, lab);
#ifndef PS4
        if (keys.toggleDecor) {
            keys.toggleDecor=false;
            if (!keys.modal) room.decor.enabled=!room.decor.enabled;
        }
        if (keys.toggleGrade) {
            keys.toggleGrade=false;
            if (!keys.modal) room.grading.settings.enabled=!room.grading.settings.enabled;
        }
#endif
#ifdef _WIN32
        if (keys.toggleDisplay) {
            keys.toggleDisplay = false;
            setDisplay(!(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN), true);
        }
#endif
        return in;
    }
    bool present() {
#ifdef PS4
        if (console.active()) {
            if (console.present(pixels())) return true;
            console.close();
            checkpoint("VideoOut fallback");
            if (!openWindow(width, height)) return false;
        }
        if (copyConsoleFrame(*screen, pixels(), width, height))
            return !SDL_UpdateWindowSurface(window);
#endif
#ifndef PS4
        // Fullscreen changes can invalidate the surface.
        screen = SDL_GetWindowSurface(window);
        if (!screen) return false;
        SDL_Rect view = menuViewport(screen->w, screen->h);
        int w = view.w, h = view.h;
        if (!w || !h) return true;
        // Window surfaces may rotate. Clear only the bars, including odd margins.
        if (w != screen->w || h != screen->h) {
            SDL_Rect bars[]={{0,0,view.x,h},{view.x+w,0,screen->w-view.x-w,h},
                             {0,0,w,view.y},{0,view.y+h,w,screen->h-view.y-h}};
            if(SDL_FillRects(screen,bars,4,0)) return false;
        }
        int blit = w == width && h == height
                       ? SDL_BlitSurface(buffer, nullptr, screen, &view)
                       : SDL_BlitScaled(buffer, nullptr, screen, &view);
#else
        int blit = screen->w == width && screen->h == height
                       ? SDL_BlitSurface(buffer, nullptr, screen, nullptr)
                       : SDL_BlitScaled(buffer, nullptr, screen, nullptr);
#endif
        return !blit && !SDL_UpdateWindowSurface(window);
    }
#ifdef TRAV_SERIAL_BOOT
    // Only the main thread writes these checkpoints. Close each one before
    // entering native code so the last completed step survives an abrupt exit.
    static void checkpoint(const char *step, bool reset=false) {
#ifdef PS4
        const char *path="/data/Travessia-143.log";
#else
        const char *path="Travessia-143.log";
#endif
        if (auto f=fopen(path,reset?"w":"a")) {
            fprintf(f,"%s\n",step);
            fclose(f);
        }
    }
    void loading(const char *label) {
        checkpoint(label);
        SDL_FillRect(buffer,nullptr,0xff101522);
        Interface::Canvas ui{pixels()};
        ui.text(Interface::Small,Interface::safeX,207,"RUÍNAS DO SILÊNCIO",Interface::bronze);
        ui.text(Interface::Title,Interface::safeX,326,"Travessia");
        ui.rule(Interface::safeX,363,723);
        ui.text(Interface::Body,Interface::safeX,480,label);
        present();
    }
#endif
    static int SDLCALL prepare(void *user) {
        auto &scene = ((Game *)user)->room;
#ifdef PS4
        const char *path = "/app0/assets/motion.bin";
#else
        const char *path = "assets/motion.bin";
#endif
        return scene.init(path);
    }
    static double seconds() { return double(SDL_GetPerformanceCounter()) / SDL_GetPerformanceFrequency(); }
    bool movie(Sound &sound, Controls &keys, bool &done,bool prologue=false) {
        FilmTrack picture, track;
        if (!picture.open(AVMEDIA_TYPE_VIDEO,prologue) || !picture.next()) {
            SDL_Log("Abertura: falha no video");
            return false;
        }
        auto *image = (unsigned *)SDL_malloc(bytes);
        auto *ring = new (std::nothrow) FilmAudio;
        auto dev = sound.device;
        bool audio = !prologue && ring && dev && track.open(AVMEDIA_TYPE_AUDIO) && ring->clock(dev, track) >= 0;
        if(prologue && ring)ring->eof=true;
        bool ready = image && picture.rgb(image);
        bool pending = ready && picture.next();
        if (dev) {
            SDL_LockAudioDevice(dev);
            sound.readFilm = [](void *p, int16_t *out, int n) { ((FilmAudio *)p)->mix(out, n); };
            sound.film = ring;
            SDL_UnlockAudioDevice(dev);
        }
        bool toggle = keys.captions, armed = false, unused = false;
        double start = seconds(), lastTick = start, hold = -1, notice = -1;
        auto *video = picture.source->streams[picture.index];
        double t = 0, end = video->duration * av_q2d(video->time_base);
        if (end <= 0)
            end = video->nb_frames * av_q2d(av_inv_q(video->avg_frame_rate));
        if (!ready)
            SDL_Log("Abertura: %dx%d fmt %d %s", picture.frame->width, picture.frame->height,
                    picture.frame->format, SDL_GetError());
        int previous = -1, shown = 0, decoded = 1;
        while (ready && !done) {
            auto input = poll(keys, unused, done);
            auto now = seconds();
            if (!input.jump) {
                armed = true;
                hold = -1;
            } else if (armed && hold < 0)
                hold = now;
            if (hold >= 0 && now - hold >= .8) {
                if (audio) {
                    SDL_LockAudioDevice(dev);
                    ring->fade = 2880;
                    SDL_UnlockAudioDevice(dev);
                    SDL_Delay(65);
                }
                break;
            }
            if (!prologue && keys.captions && !toggle) {
                prefs.captions = !prefs.captions;
                notice = now + 1;
            }
            toggle = keys.captions;
            if (audio) {
                int count = ring->clock(dev, track);
                if (count != previous)
                    lastTick = now;
                previous = count;
                if (count < 0 || now - lastTick > .4) {
                    SDL_LockAudioDevice(dev);
                    ring->fade = 0;
                    SDL_UnlockAudioDevice(dev);
                    audio = false;
                    start = now - t;
                } else
                    t = count / 48000.;
            }
            if (!audio)
                t = now - start;
            if (t >= end)
                break;
            bool changed = !shown;
            while (pending && picture.time() <= t + .002) {
                ++decoded;
                if (picture.time() + 1. / 24 > t) {
                    ready = picture.rgb(image);
                    changed = true;
                }
                pending = picture.next();
            }
            if (changed || keys.redraw || hold >= 0 || notice > now) {
                if (changed)
                    ++shown;
                memcpy(pixels(), image, bytes);
                if (!prologue && prefs.captions)
                    FilmText::caption(pixels(), t);
                if (hold >= 0 || notice > now) {
                    FilmText::shade(pixels(), 0, 185, .68f);
                    Interface::Canvas{pixels()}.center(Interface::Body,100,hold>=0?"Segure para pular":prefs.captions?"Legendas ativadas":"Legendas desativadas");
                    if (hold >= 0)
                        rect({735, 128, int(450 * (now - hold) / .8), 3}, 228);
                }
                if (!present())
                    done = true;
            }
            SDL_Delay(changed ? 1 : 3);
        }
        if (dev) {
            SDL_LockAudioDevice(dev);
            sound.film = nullptr;
            sound.regionGain = 0;
            SDL_UnlockAudioDevice(dev);
        }
        if (ready)
            memcpy(pixels(), image, bytes);
#ifndef PS4
        if (SDL_getenv("TRAVESSIA_TRACE")) {
            FILE *trace = fopen("abertura.log", "a");
            if (trace) {
                fprintf(trace, "prologue=%d time=%.3f wall=%.3f decoded=%d shown=%d audio=%d underruns=%d subtitles=%d\n",
                        prologue,t, seconds() - start, decoded, shown, audio, ring ? ring->underruns : -1, prefs.captions);
                fclose(trace);
            }
        }
#endif
        if(prologue && hold>=0 && ready){
            // Skipping keeps the decoded image as a valid source for the handoff.
            muteJump=true;
        }
        delete ring;
        SDL_free(image);
        return ready && shown>0;
    }
    void prologueFallback(Controls &keys,bool &done,const Motion &m,const Combat &c,const Journey &j){
        const double start=seconds();
        double hold=-1;
        bool armed=false;
        while(!done){
            const float t=float(seconds()-start);
            if(t>=12)break;
            bool unused=false;
            const auto in=poll(keys,unused,done);
            if(!in.jump){armed=true;hold=-1;}
            else if(armed&&hold<0)hold=seconds();
            if(hold>=0&&seconds()-hold>=.8)break;
            Motion shot=m;
            const float ease=Motion::ease((t-7.6f)/4.4f);
            shot.camY=m.camY+118*(1-ease);
            shot.cam=m.cam+30*(1-ease);
            shot.time=t;
            room.openingPose=t<3.7?0:t<4?1:t<4.25?2:t<5?std::min(11,3+int((t-4.25)*12)) : t<5.5?11:-1;
            room.draw(pixels(),shot,&c,0,false,&j);
            if(!present())done=true;
            SDL_Delay(16);
        }
        room.openingPose=-1;
    }
    void prologueHandoff(Controls &keys,bool &done,Motion &m,Combat &c,Journey &j){
        auto *from=static_cast<unsigned*>(SDL_malloc(bytes));
        auto *to=static_cast<unsigned*>(SDL_malloc(bytes));
        if(from&&to){
            memcpy(from,pixels(),bytes);
            room.explore(to,m,c,j);
            const double begin=seconds();
            while(!done){
                bool unused=false;
                poll(keys,unused,done);
                menuDown=keys.menu;
                const unsigned alpha=unsigned(256*Motion::ease(float((seconds()-begin)/.42)));
                auto dst=pixels();
                for(int i=0;i<width*height;++i)dst[i]=blend2(from[i],to[i],alpha);
                if(!present())done=true;
                if(alpha>=256)break;
                SDL_Delay(10);
            }
        }else{
            room.explore(pixels(),m,c,j);
            if(!present())done=true;
        }
        SDL_free(to);
        SDL_free(from);
        muteJump=true;
    }
    void dissolve(Controls &keys, bool &done, Motion &m, Combat &c, Journey &j, bool fresh) {
        if(prefs.reduceMotion){
            room.explore(pixels(),m,c,j);
            if(!present())done=true;
            muteJump=true;
            return;
        }
        auto *from = (unsigned *)SDL_malloc(bytes);
        auto *to = (unsigned *)SDL_malloc(bytes);
        if (from && to) {
            memcpy(from, pixels(), bytes);
            if (fresh)
                room.draw(to, m, &c, j.wait, false);
            else
                room.explore(to, m, c, j);
            for (int pass = 0; pass < (fresh ? 2 : 1) && !done; pass++) {
                if (pass) {
                    memcpy(from, to, bytes);
                    room.explore(to, m, c, j);
                }
                double start = seconds();
                for (;;) {
                    bool unused = false;
                    muteJump = poll(keys, unused, done).jump;
                    menuDown = keys.menu;
                    if (done)
                        break;
                    unsigned a = unsigned(256 * UiAnim::reveal(seconds()-start,pass?.48:.82,UiAnim::Ease::InOut));
                    auto dst = pixels();
                    for (int i = 0; i < width * height; i++)
                        dst[i] = blend2(from[i], to[i], a);
                    if (!present())
                        done = true;
                    if (a == 256)
                        break;
                    SDL_Delay(8);
                }
            }
        }
        SDL_free(from);
        SDL_free(to);
    }
    bool movementRange(Controls &keys,bool &done){
        keys.ropeGameplay=false;
        MovementRange::Trial trial;
        HeroAnimation::Review review;
        CombatRange::Trial sparring;
        Fauna::Trial fauna;
        trial.reset();
        bool reviewing=false;
        int mode=0;
        auto frequency=SDL_GetPerformanceFrequency();
        if(!frequency) return false;
        SimulationClock clock{SDL_GetPerformanceCounter(),frequency};
        uint64_t lastFrame=uint64_t(-1);
        bool show=false, leaveReady=false;
        keys.modal=false;
        while(!done){
            auto now=SDL_GetPerformanceCounter();
            unsigned steps=clock.take(now);
            if(!steps){SDL_Delay(1);continue;}
            auto input=poll(keys,show,done,mode==2?&fauna.combat.lab:mode==1?&sparring.combat.lab:nullptr);
            leaveReady|=!keys.menu;
            if(done || (keys.menu && leaveReady)) break;
            if(keys.lost) {input={};trial.releaseJump=true;}
            if (keys.combatPractice && !keys.lost) {
                mode=(mode+1)%3;
                reviewing=false;
                if(mode==1) sparring.reset();
                else if(mode==2 && room.fauna.load()) fauna.reset();
                else {mode=0;trial.releaseJump=true;}
                input={};
            }
            if (mode==2) {
                auto &c=fauna.combat;
                if(keys.lost)c.clearIntents();
                if(keys.talk.log)c.lab.boxes=!c.lab.boxes;
                if(keys.reset||keys.swap) {
                    if(keys.swap) fauna.advanced=!fauna.advanced;
                    fauna.reset();
                    input={};
                    keys.request=Cut::None;
                }
                while(steps--) {
                    fauna.step(input,keys.request);
                    input.tap=input.dash=input.evade=input.hurt=false;
                    keys.request=Cut::None;
                }
                sound.practice(fauna.motion,c);
                room.fauna.listen(sound,fauna.motion,fauna.field);
                c.sounds=0;
                if(lastFrame==clock.frame(now)) continue;
                lastFrame=clock.frame(now);
                fauna.draw(room,pixels(),room.fauna,keys.padMode);
                if(!present())return false;
                continue;
            }
            if (mode==1) {
                auto &c=sparring.combat;
                if (keys.lost) c.clearIntents();
                if (keys.talk.log) c.lab.boxes=!c.lab.boxes;
                if (keys.reset || keys.swap) {
                    if (keys.swap) sparring.advanced=!sparring.advanced;
                    sparring.reset();
                    input={};
                }
                while(steps--) {
                    sparring.step(input,keys.request,keys.use);
                    input.tap=input.dash=input.evade=false;
                    keys.request=Cut::None;
                    keys.use=false;
                }
                sound.practice(sparring.motion,c);
                c.sounds=0;
                if (lastFrame==clock.frame(now)) continue;
                lastFrame=clock.frame(now);
                sparring.draw(room,pixels(),keys.padMode);
                if (!present()) return false;
                continue;
            }
            if(keys.animation && !keys.lost){
                reviewing=!reviewing;
                if(reviewing)review.restart();
                else trial.releaseJump=true;
            }
            if(reviewing){
                if(!keys.lost && keys.horizontal)review.select(keys.horizontal);
                else if(!keys.lost && keys.reset)review.restart();
                while(steps--)review.step();
                if(lastFrame==clock.frame(now))continue;
                lastFrame=clock.frame(now);
                review.draw(room,pixels(),keys.padMode);
                if(!present())return false;
                continue;
            }
            if(keys.talk.log && !keys.lost){
                trial.tuning=!trial.tuning;
                trial.releaseJump=true;
            }else if(!keys.lost && trial.tuning){
                if(keys.reset) trial.tune.movement={};
                else trial.choose(int(keys.talk.down)-int(keys.talk.up),keys.horizontal);
            }else if(!keys.lost && (keys.reset || keys.swap)){
                if(keys.swap)trial.station=(trial.station+1)%trial.count;
                trial.reset();
                input={};
            }
            while(steps--){
                trial.step(input);
                input.tap=input.dash=false;
            }
            if(lastFrame==clock.frame(now))continue;
            lastFrame=clock.frame(now);
            trial.draw(room,pixels(),keys.padMode);
            if(!present()) return false;
        }
        return true;
    }
    Menus::Action navigate(Controls &keys, Journey &j, const Motion &m, bool &done, bool title, bool direct=false) {
        menuFade.cancel();
        Menus nav(title,j.journal.current.revision!=0,direct);
        nav.deferRestart=true;
        std::vector<unsigned> still;
        if(!title)Interface::Kit::captureHalf(pixels(),still);
        keys.modal=true;
#ifndef PS4
        SDL_ShowCursor(SDL_ENABLE);
#endif
        bool dirty=true,unused=false;
        Menus::Action action=Menus::Stay;
        int repeat=0;
        double next=0,lastFrame=seconds(),lastPaint=0;
        bool animationDirty=false;
        nav.enterVisuals(prefs.reduceMotion);
        if(!title){menuFade.begin(pixels(),prefs.reduceMotion,175);sound.menuCue(Sound::MenuCue::Open);}
#ifdef PS4
        constexpr double animationInterval=1.0/30;
#else
        constexpr double animationInterval=1.0/60;
#endif
        while(!done){
            auto state=windowFlags();
            poll(keys,unused,done);
            bool pause=keys.menu&&!menuDown;
            menuDown=keys.menu;
            auto cmd=keys.talk;
            int held=!!(keys.prev&LabButtons::Right)-!!(keys.prev&LabButtons::Left);
            int dx=keys.horizontal;
            auto now=seconds();
            if(!held||cmd.cancel||nav.page!=Menus::SettingsPage||nav.row>=3)repeat=0;
            else if(dx){repeat=held;next=now+.38;}
            else if(held==repeat&&now>=next){dx=held;next=now+.085;}
            const bool cancelled=cmd.cancel;
            if(cancelled){cmd={};pause=false;dx=0;keys.mapKey=false;}
            if(done)break;
            dirty|=cmd.confirm||cmd.back||cmd.log||cmd.up||cmd.down||dx||pause||keys.mapKey||
                nav.pad!=keys.padMode||state!=windowFlags();
            nav.pad=room.npcs.gamepad=keys.padMode;
            auto last=nav.page;
            int lastRow=nav.row, effectMode=prefs.effectMode;
            const auto ms=std::min(.25,now-lastFrame)*1000;
            animationDirty|=nav.advanceVisuals(ms,prefs.reduceMotion);
            animationDirty|=menuFade.opacity.advance(ms);
            lastFrame=now;
#ifndef PS4
            const bool navigation = cmd.confirm || cmd.back || cmd.up || cmd.down || dx || pause || keys.mapKey;
            if (cancelled || navigation || keys.padMode) {
                dirty |= nav.mouseMode;
                nav.mouseMode = false;
                nav.pressedRow = nav.volumeDrag = -1;
                nav.mapDragging = false;
            } else if (keys.pointer.event()) {
                if (auto *surface = SDL_GetWindowSurface(window)) {
                    int w,h;
                    SDL_GetWindowSize(window,&w,&h);
                    auto locate = [&](SDL_Point p) { return menuPoint(p.x,p.y,w,h,surface->w,surface->h); };
                    dirty |= !nav.mouseMode;
                    nav.mouseMode = true;
                    dirty |= nav.point(keys.pointer,locate({keys.pointer.x,keys.pointer.y}),
                                       locate(keys.pointer.down),locate(keys.pointer.up),
                                       cmd,dx,prefs,j.journal,sound);
                }
            }
#endif
            action=nav.input(cmd,dx,pause,keys.mapKey,prefs,j.journal,sound);
            if(nav.page==Menus::Relics)nav.relicMask=j.known();
#ifdef _WIN32
            if(action==Menus::Display){
                setDisplay(!(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN),true);
                action=Menus::Stay;
            }
#endif
            room.reduceUi=prefs.reduceMotion;
            if(prefs.effectMode!=effectMode)applyEffects();
            if(action!=Menus::Stay){
                sound.menuCue(action==Menus::Resume?Sound::MenuCue::Close:Sound::MenuCue::Confirm);
                if(action==Menus::Resume&&!title&&lastPaint>0)menuFade.begin(pixels(),prefs.reduceMotion,135);
                else menuFade.cancel();
                break;
            }
            if(nav.page!=last||nav.row!=lastRow){
                if(nav.page!=last&&lastPaint>0)menuFade.begin(pixels(),prefs.reduceMotion);
                nav.retargetVisuals(last,lastRow,prefs.reduceMotion);
                sound.menuCue(nav.page==last?Sound::MenuCue::Focus:
                              cmd.back?Sound::MenuCue::Close:Sound::MenuCue::Confirm);
            }else if(cmd.back||cmd.confirm)
                sound.menuCue(cmd.back?Sound::MenuCue::Close:Sound::MenuCue::Confirm);
            if(room.reduceUi){
                animationDirty|=menuFade.active();
                menuFade.cancel();
                animationDirty|=nav.advanceVisuals(0,true);
            }
            animationDirty|=nav.page==Menus::Home&&!room.reduceUi;
            if(dirty||keys.redraw||(animationDirty&&now-lastPaint>=animationInterval)){
                if(nav.page==Menus::Pause) Interface::Kit::paintHalf(pixels(),still);
                nav.draw(pixels(),j,m,room.npcs,prefs,windowFlags()&SDL_WINDOW_FULLSCREEN,&room.gallery);
                menuFade.draw(pixels());
                animationDirty=false;
                lastPaint=now;
                if(!present())done=true;
                dirty=false;
            }
#ifdef PS4
            if(!dirty && action==Menus::Stay)sceKernelUsleep(4000);
#else
            SDL_Delay(8);
#endif
        }
        if(!title)Interface::Kit::paintHalf(pixels(),still);
#ifndef PS4
        SDL_ShowCursor(SDL_DISABLE);
#endif
        keys.modal=false;
        muteJump=true;
        return action;
    }
    void opening(Controls &keys,bool &done,Journey &j){
        bool before=prefs.captions;
        movie(sound,keys,done);
        if(prefs.captions!=before)prefs.store(j.journal,true);
    }
    bool awaitRoom(int site,bool duel,Controls &keys,bool &done) {
        const auto begin=SDL_GetTicks();
        while(!done){
            const auto state=room.stream.request(site,duel);
            if(state==RoomStream::Ready)return true;
            if(state==RoomStream::Failed || SDL_GetTicks()-begin>=2000)break;
            bool show=false;
            poll(keys,show,done);
            if(keys.talk.back)break;
            SDL_Delay(2);
        }
        room.stream.abandon();
        SDL_Log("Unable to prepare room %d",site);
        return false;
    }
    bool newAdventure(Journey &j,Combat &c,Motion &m,Controls &keys,bool &done){
        int start=Ruins::world().start;
        if(!awaitRoom(start,false,keys,done))return false;
        if(j.journal.current.valid() && !j.journal.restart()){
            j.announce("FALHA AO SALVAR A NOVA JORNADA");
            return false;
        }
        if(!room.stream.activate(start))return false;
        Journal saved=j.journal;
        j=Journey{};j.journal=saved;c=Combat{};m=Motion{};
        auto p=Ruins::level(start).find(Ruins::Start);
        j.checkpoint=start;
        j.enter(c,m,start,p->x,p->y,true);
        if(Ruins::prologueRoom(start)==0){
            m.cam=m.followX=0;
            m.camY=m.followY=832-Prologue::viewH/2;
        }
        SDL_FillRect(buffer,nullptr,0);
#ifdef TRAV_SERIAL_BOOT
        // Diagnostic build. Replay remains available from the pause menu.
        checkpoint("First scene");
        j.fade=Journey::span;
        muteJump=true;
#else
        if(Ruins::prologueRoom(start)==0){
            if(!movie(sound,keys,done,true) && !done)prologueFallback(keys,done,m,c,j);
            if(!done){
                sound.update(m,c,j);
                prologueHandoff(keys,done,m,c,j);
            }
        }else{
            opening(keys,done,j);
            sound.update(m,c,j);
            dissolve(keys,done,m,c,j,true);
        }
#endif
        return true;
    }
    bool openWindow(int viewWidth, int viewHeight) {
#ifdef PS4
        if (SDL_InitSubSystem(SDL_INIT_VIDEO)) return false;
#endif
        window = SDL_CreateWindow("Travessia", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  viewWidth, viewHeight, 0);
        if (!window) return false;
#ifdef _WIN32
        if (preference()) setDisplay(true, false);
#endif
        screen = SDL_GetWindowSurface(window);
        return screen != nullptr;
    }
    bool play() {
        int viewWidth = width, viewHeight = height;
#ifdef _WIN32
        SDL_Rect desktop{};
        if (!SDL_GetDisplayUsableBounds(0, &desktop)) {
            int unit = int(fminf((desktop.w - 16) / 16.f, (desktop.h - 52) / 9.f));
            if (unit > 0 && unit < 120) {
                viewWidth = 16 * unit;
                viewHeight = 9 * unit;
            }
        }
#endif
#ifdef PS4
        const bool direct = console.open(width, height);
        if (!direct && !openWindow(viewWidth, viewHeight)) return false;
#else
        if (!openWindow(viewWidth, viewHeight)) return false;
#endif
        buffer = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_ARGB8888);
        if (!buffer || buffer->pitch != width * 4)
            return false;
        SDL_SetSurfaceBlendMode(buffer, SDL_BLENDMODE_NONE);
#if defined(_WIN32)
        char path[2048];
        char *baseDir = SDL_GetBasePath();
        snprintf(path, sizeof path, "%sRuinas-do-Silencio.ldtk", baseDir ? baseDir : "");
        SDL_free(baseDir);
#elif defined(PS4)
        const char *path = nullptr;
#else
        const char *path = "ldtk/Ruinas-do-Silencio.ldtk";
#endif
        if (!Ruins::world().load(path)) {
#ifndef PS4
            SDL_ShowSimpleMessageBox(
                SDL_MESSAGEBOX_ERROR, "Travessia",
                "Mapa LDtk invalido. Verifique Collision, Pontos e as chegadas ou remova a copia externa.",
                window);
#endif
            return false;
        }
        Controls controls;
        Motion m;
        Combat combat;
        Journey journey;
#ifdef PS4
        journey.begin(combat, m, "TRAVESSIA");
#else
        char *folder = SDL_GetPrefPath("Travessia", "Greybox");
        journey.begin(combat, m, folder);
        SDL_free(folder);
#endif
#ifdef TRAV_SERIAL_BOOT
        checkpoint("Interface",true);
#ifdef PS4
        checkpoint(console.active() ? "VideoOut 1080p" : "SDL VideoOut");
#endif
#endif
        if(!Interface::kit().load())return false;
        prefs.store(journey.journal,false);
        prefs.apply(sound);
        bool show=false,done=false;
#ifdef TRAV_SERIAL_BOOT
        // The title needs only the UI. Avoid simultaneous decoder, mixer and
        // menu startup on OpenOrbis. Keep the existing PC prefetch path.
        checkpoint("Menu");
        auto choice=navigate(controls,journey,m,done,true);
        if(done||choice==Menus::Quit){checkpoint("Exit");return true;}
        const bool silent=(controls.prev & LabButtons::Debug)!=0;
        auto progress=[&](const char *name){loading(name);};
#ifdef PS4
        const char *motionPath="/app0/assets/motion.bin";
#else
        const char *motionPath="assets/motion.bin";
#endif
        if(!room.loadRegion(motionPath,progress)) {
            checkpoint("Asset failure");
            Interface::Canvas{pixels()}.text(Interface::Menu,160,520,"Falha de leitura");
            present();
            while (!done) {
                poll(controls,show,done);
                if (controls.talk.back) break;
                SDL_Delay(20);
            }
            return true;
        }
        loading("09   Dispositivo de áudio");
        checkpoint(silent?"Audio bypass":sound.start()?"Audio OK":"Audio unavailable");
        loading("10   Entrada na sala");
        checkpoint(choice==Menus::New?"New":"Continue");
#else
        SDL_Thread *loader=SDL_CreateThread(prepare,"Nascente",this);
        int loaded=loader?0:prepare(this);
        if(!sound.start())SDL_Log("Audio: %s",SDL_GetError());
        auto choice=navigate(controls,journey,m,done,true);
        if(loader)SDL_WaitThread(loader,&loaded);
        if(done||choice==Menus::Quit)return true;
        if(!loaded)return false;
#endif
        platformEffects=room.vfx.cfg.quality;
        room.reduceUi=prefs.reduceMotion;
        applyEffects();
        room.live=true;
        while(!done){
            if(choice==Menus::MovementTrial){
                if(!movementRange(controls,done)) return false;
                if(done) return true;
                choice=navigate(controls,journey,m,done,true);
                if(done||choice==Menus::Quit)return true;
                continue;
            }
            bool ready=choice==Menus::New ? newAdventure(journey,combat,m,controls,done) :
                awaitRoom(m.site,m.sanctum,controls,done) && room.stream.activate(m.site,m.sanctum);
            if(ready)break;
            if(done)return true;
            SDL_FillRect(buffer,nullptr,0xff101522);
            Interface::Canvas{pixels()}.center(Interface::Body,480,"Não foi possível abrir a sala inicial.");
            present();
            while(!done){
                poll(controls,show,done);
                if(controls.talk.back || controls.talk.confirm)break;
                SDL_Delay(8);
            }
            if(done)return true;
            choice=navigate(controls,journey,m,done,true);
            if(done||choice==Menus::Quit)return true;
        }
        auto freq = SDL_GetPerformanceFrequency();
        if (!freq)
            return false;
        Uint64 start = SDL_GetPerformanceCounter(), mark = start;
        SimulationClock clock{start,freq};
        uint64_t lastFrame=uint64_t(-1);
        int rate = 0, frames = 0;
        Uint64 lastUiFrame=start;
#ifdef TRAV_SERIAL_BOOT
        bool firstDisplayed=false,startedScene=false;
#endif
#ifdef PS4
        Uint64 logicTotal=0,drawTotal=0,presentTotal=0;
        unsigned samples=0;
        double logicMs=0,drawMs=0,presentMs=0;
        bool loggedPerformance=false;
        show=true;
#endif
        while (!done) {
            auto now = SDL_GetPerformanceCounter();
            unsigned steps=clock.take(now);
            if(!steps){
#ifdef PS4
                sceKernelUsleep(400);
#else
                SDL_Delay(1);
#endif
                continue;
            }
            controls.modal=journey.book.open();
            controls.ropeGameplay=m.site>=0 && !m.sanctum && m.knows(Abilities::Rope);
            auto input = poll(controls, show, done, &combat.lab);
            room.npcs.gamepad=controls.padMode;
            if(controls.modal && (done || controls.menu)) controls.talk.cancel=true;
            bool reading=journey.interact(combat,m,controls.talk,
                controls.use && controls.request==Cut::None && !controls.reset && !controls.swap,steps);
            if (reading || controls.lost) combat.clearIntents();
            if(reading){
                controls.reset=controls.swap=false;
                muteJump=true;
                steps=0;
            }
            bool menu = controls.menu && !menuDown;
            menuDown = controls.menu;
            bool map=controls.mapKey && m.site>=0 && !m.sanctum;
            if ((menu || map) && !reading && !done) {
                combat.clearIntents();
                // Freeze the world without displaying stale interaction prompts.
                room.draw(pixels(),m,&combat,journey.wait,true,&journey);
                auto result=navigate(controls,journey,m,done,false,map);
                if(result==Menus::Quit)done=true;
                if(!done && result==Menus::New &&
                   !newAdventure(journey,combat,m,controls,done) && !done && !journey.toast)
                    journey.announce("NÃO FOI POSSÍVEL ABRIR A SALA");
                if(!done && result==Menus::LoadSaved){
                    int target=journey.journal.current.rest;
                    if(awaitRoom(target,false,controls,done) && room.stream.activate(target)){
                        auto saved=journey.journal;
                        journey=Journey{};
                        journey.journal=saved;
                        journey.enterSaved(combat,m);
                    }else if(!done)journey.announce("NÃO FOI POSSÍVEL ABRIR A SALA");
                }
                if(!done && result==Menus::Replay) {
                    opening(controls,done,journey);
                    dissolve(controls, done, m, combat, journey, false);
                }
                start = mark = SDL_GetPerformanceCounter();
                frames=0;
                clock.reset(start);
                lastFrame=uint64_t(-1);
                lastUiFrame=start;
#ifdef PS4
                logicTotal=drawTotal=presentTotal=samples=0;
#endif
                continue;
            }
            if (muteJump && !reading) {
                muteJump = input.jump;
                input.tap = input.jump = false;
            }
            if(!combat.life.alive() && controls.talk.confirm && !reading && combat.life.fallen>62)
                controls.reset=true;
            if (controls.reset || controls.swap) {
                if (controls.swap) {
                    int target=m.site<0 && !m.arena?journey.checkpoint:-1;
                    bool labBoss=m.site>=0;
                    if(awaitRoom(target,labBoss,controls,done) && room.stream.activate(target,labBoss))
                        journey.training(combat,m);
                    else if(!done)journey.announce("NÃO FOI POSSÍVEL ABRIR O TREINO");
                } else journey.retry(combat, m);
                controls.request = Cut::None;
                input = {};
            }
            while (steps--) {
                if(!room.admit(journey,input))break;
                journey.step(combat, m, input, controls.request, controls.use);
                controls.use = false;
                controls.request = Cut::None;
                input.tap = input.dash = input.hurt = input.evade = input.rope = false;
                controls.ropePending=false;
            }
            if(lastFrame==clock.frame(now))continue;
            lastFrame=clock.frame(now);
            sound.update(m, combat, journey);
            room.fauna.listen(sound,m,journey.wild);
            combat.sounds = 0;
#ifdef TRAV_SERIAL_BOOT
            if(!firstDisplayed && journey.fade<Journey::span-6) { checkpoint("Drawing"); firstDisplayed=true; }
#endif
#ifdef PS4
            const auto drawStart=SDL_GetPerformanceCounter();
#endif
            double uiDelta=std::min(250.0,1000.0*double(now-lastUiFrame)/freq);
            lastUiFrame=now;
            room.explore(pixels(), m, combat, journey,uiDelta);
            if(menuFade.active()){
                menuFade.opacity.advance(uiDelta);
                menuFade.draw(pixels());
            }
#ifdef PS4
            const auto drawEnd=SDL_GetPerformanceCounter();
#endif
            if (now - mark >= freq) {
                rate = int(frames * double(freq) / (now - mark) + .5);
                frames = 0;
                mark = now;
#ifdef PS4
                if(samples){
                    double ms=1000.0/(double(freq)*samples);
                    logicMs=logicTotal*ms;
                    drawMs=drawTotal*ms;
                    presentMs=presentTotal*ms;
                    logicTotal=drawTotal=presentTotal=0;
                    samples=0;
                    if(startedScene&&!loggedPerformance){
                        char line[128];
                        snprintf(line,sizeof line,"FPS %d | CPU %.1f | Cena %.1f | TV %.1f ms",rate,logicMs,drawMs,presentMs);
                        checkpoint(line);
                        loggedPerformance=true;
                    }
                }
#endif
            }
            if (show){
#ifdef PS4
                char line[128];
                snprintf(line,sizeof line,"%d FPS   CPU %.1f   Cena %.1f   TV %.1f ms",rate,logicMs,drawMs,presentMs);
                Interface::Canvas ui{pixels()};
                ui.rect(96,194,610,43,0x0e1520,233);
                ui.text(Interface::Small,112,224,line,Interface::ivory);
#else
                fps(rate);
#endif
            }
#ifdef PS4
            const auto presentStart=SDL_GetPerformanceCounter();
#endif
            if (!present())
                return false;
#ifdef PS4
            logicTotal+=drawStart-now;
            drawTotal+=drawEnd-drawStart;
            presentTotal+=SDL_GetPerformanceCounter()-presentStart;
            ++samples;
#endif
#ifdef TRAV_SERIAL_BOOT
            if(firstDisplayed && !journey.fade && !startedScene){checkpoint("Gameplay");startedScene=true;}
#endif
            ++frames;
        }
        return true;
    }
};
int main(int, char **) {
    SDL_SetMainReady();
#ifdef PS4
    constexpr Uint32 init = SDL_INIT_TIMER | SDL_INIT_EVENTS;
#else
    constexpr Uint32 init = SDL_INIT_VIDEO;
#endif
    if (SDL_Init(init))
        return 1;
    bool ok;
    {
        auto *game = new (std::nothrow) Game;
        ok = game && game->play();
        delete game;
        if (!ok)
            fprintf(stderr, "Falha de video ou assets/motion.bin: %s\n", SDL_GetError());
    }
    SDL_Quit();
    return ok ? 0 : 1;
}
