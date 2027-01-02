#pragma once
#include "profiling.h"
#include "actor.h"
#include "hud.h"
#include "guardian_art.h"
#include "scenery.h"
#include "gallery.h"
#include "npc_art.h"
#include "scatter.h"
#include "vfx.h"
#include "combat_fx_art.h"
#include "interativos_art.h"
#include "room_stream.h"
#include "prologue_art.h"
#include "vivo.h"
#include "fauna_art.h"
#include "rope_art.h"
#include <string.h>
struct Room {
    static constexpr int bw = 2784, bh = 1440;
    unsigned *sky = nullptr;
    Actor actor;
    Calcario stone;
    Nascente props;
    Gallery gallery;
    Lua::Art lua;
    Vivo::Art vivo;
    Prologue::Art prologueArt;
    int openingPose=-1;
    Rope::Art ropeArt;
    Scatter::Garden decor;
    Vfx::System vfx;
    CombatFeedback::Atlas combatArt;
    Interactive::Art interactiveArt;
    bool reduceUi=false,uiSanctum=false;
    int uiSite=-3;
    float uiTime=0;
    unsigned interactiveEffect=0, abilityEffect=0;
    bool reducedGraphics=false;
    void useReducedGraphics(){
        reducedGraphics=true;
        lighting.cfg.quality=std::min(lighting.cfg.quality,1);
        vfx.cfg.quality=std::min(vfx.cfg.quality,1);
        gallery.reducedGraphics=true;
    }
    Light::System lighting;
    Grading::State grading;
    NpcArt npcs;
    Fauna::Pack fauna;
    Hud hud;
    RoomStream stream{gallery,npcs,props};
    bool live=false;
    bool waiting=false;
#ifdef SDL_MAJOR_VERSION
    Uint32 waitStart=0;
#endif
    // Called immediately before the simulation step which commits the room.
    bool admit(Journey &j,Input in={}) {
        if(!j.arrivalDue()){waiting=false;return true;}
        auto ready=j.destination<0?RoomStream::Failed:stream.request(j.destination,j.duel);
        if(ready==RoomStream::Ready && stream.activate(j.destination,j.duel)){
            waiting=false;return true;
        }
#ifdef SDL_MAJOR_VERSION
        if(!waiting) waitStart=SDL_GetTicks();
        if(SDL_GetTicks()-waitStart>=Crossing::maxWaitMs) ready=RoomStream::Failed;
#endif
        waiting=true;
        bool retreat=j.crossing && ((j.direction==Ruins::Left && in.axis>.3f) ||
                                    (j.direction==Ruins::Right && in.axis<-.3f) ||
                                    (j.direction==Ruins::Top && in.down));
        if(retreat || ready==RoomStream::Failed){
            stream.abandon(); j.cancelTravel(!retreat); waiting=false;
        }
        return false;
    }

    unsigned *dusk = nullptr;
    ~Room() {
        free(sky);
        free(dusk);
    }
    bool init(const char *path) {
        return loadRegion(path,[](const char*){});
    }
    template<class Progress> bool loadRegion(const char *path,Progress progress) {
        progress("01   Luz e cor");
        lighting.init();
        grading.init();
        progress("02   Personagens");
        if (!npcs.load())return false;
        progress("03   Panoramas");
        if (!gallery.load() || !interactiveArt.load() || !lua.load() || !vivo.load() || !ropeArt.load())return false;
        if(!prologueArt.load())return false;
        progress("04   Nascente");
        if (!stone.load() || !props.loadProps())return false;
        progress("05   Protagonista");
        if (!actor.load(path) || !fauna.load() || !hud.load())return false;
        progress("06   Vegetação e efeitos");
        decor.build(gallery);
        vfx.init(gallery);
        combatArt.load();
        vfx.authoredCombat=combatArt.ready;
#ifdef PS4
        useReducedGraphics();
#endif
        return true;
    }
    bool labArt() {
        sky = (unsigned *)malloc(bw * bh * 4);
        dusk = (unsigned *)malloc(bw * bh * 4);
        if (!sky || !dusk) {
            free(sky);
            free(dusk);
            sky = dusk = nullptr;
            return false;
        }
        // A static colonnade in the distance, sampled with parallax.
        unsigned seed = 497;
        for (int y = 0; y < bh; y++)
            for (int x = 0; x < bw; x++) {
                float h = limit(y / 1020.f, 0, 1);
                float u = fabsf(float((x + 70) % 620 - 310));
                float v = limit(584 - y, 0, 700);
                float d = sqrtf((u + 103) * (u + 103) + v * v);
                float fog = limit(1.2f - h, 0, 1);
                float light = limit((359 - d) / 260, 0, 1);
                float arc = limit((d - 363) * .48f, 0, 1);
                float seam = (fabsf(d - 372) < 1 || fabsf(d - 378) < 1) ? 12 : 0;
                float far = fabsf(float((x + 103) % 124 - 62));
                float sill = limit((y - 870) / 220.f, 0, 1);
                float val = 61 + 110 * h + light * 30 - arc * fog * 43 + seam * fog - sill * 60;
                if (far < 10 && y > 725 + fabsf(far) * 3)
                    val -= 11 * (1 - sill);
                seed = 1664525 * seed + 1013904223;
                int tone = int(val) + int(seed >> 29) - 4;
                // Sunset behind a carved rosette. Both backdrops are baked once.
                float X = x - 1310, Y = y - 592;
                float radial = sqrtf(X * X + Y * Y);
                float moon = limit(189 - radial, 0, 1);
                float angle = atan2f(Y, X);
                float petal = 236 + 22 * cosf(12 * angle);
                float halo = limit(1 - radial / 800, 0, 1);
                float etch =
                    fabsf(radial - 206) < 1.6f || fabsf(radial - 215) < .8f || fabsf(radial - petal) < 2;
                float deep = limit((y - 210) / 820.f, 0, 1);
                float foglight =
                    limit((deep * .72f + .54f * halo) * (.56f + .44f * light) + .17f * arc, 0, 1);
                int noise = int(seed >> 29) - 3;
                unsigned base = blend2(0xff171b32, 0xffe9aa87, int(239 * foglight));
                base = blend2(base, 0xfff8db9e, int(239 * moon + 170 * etch));
                float tower = fabsf(fmodf(x + 176.f, 352.f) - 176);
                float ledge = 874 - 125 * tower / 176 + 55 * sinf(x * .017f);
                if (y > ledge)
                    base = blend2(base, 0xff52405a, 86);
                if (y > 960 - 85 * tower / 176 + 25 * sinf(x * .029f))
                    base = blend2(base, 0xff30293e, 132);
                if (far < 12 && radial > 259)
                    base = blend2(base, 0xff221b31, 71);
                if (y > 875)
                    base = blend2(base, 0xffd69375, int(95 * limit((y - 875) / 173.f, 0, 1)));
                dusk[y * bw + x] = 0xff000000 | ((base + noise * 0x010101) & 0xffffff);
                sky[y * bw + x] = 0xff000000 | ((tone - 12) << 16) | ((tone + 10) << 8) | (tone + 22);
            }
        return true;
    }
    static constexpr float zoom = 2.f / 3;
    static int screen(int v) { return int(floorf(v * zoom + .5f)); }
    static void box(unsigned *dst, int x, int y, int w, int h, unsigned col) {
        w = screen(x + w) - screen(x);
        h = screen(y + h) - screen(y);
        x = screen(x);
        y = screen(y);
        int x1 = x + w < width ? x + w : width, y1 = y + h < height ? y + h : height;
        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;
        for (int j = y; j < y1; j++)
            for (int i = x; i < x1; i++)
                dst[j * width + i] = col | 0xff000000;
    }
    static void graybox(unsigned *dst, const Motion &m, int cx, int cy) {
        std::fill_n(dst, width * height, 0xff202935);
        for (int x = -cx % 240; x < Motion::viewW; x += 240)
            box(dst, x, 0, 2, Motion::viewH, 0x283543);
        for (int y = -cy % 240; y < Motion::viewH; y += 240)
            box(dst, 0, y, Motion::viewW, 2, 0x283543);
        for (const auto &b : m.layout()) {
            int x = b.x - cx, y = b.y - cy;
            box(dst, x, y, b.w, b.h, b.ledge ? 0xa07746 : 0x556573);
            box(dst, x, y, b.w, 4, b.ledge ? 0xeac28d : 0x95a5ad);
        }
    }
    void explore(unsigned *dst, const Motion &m, const Combat &c, const Journey &j,double uiMs=-1) {
        TRAV_ZONE("Explore");
        if (!stream.showing(m.site,m.sanctum) && (live || !stream.prime(m.site,m.sanctum))) return;
        bool restart=uiSite!=m.site||uiSanctum!=m.sanctum||m.time<uiTime;
        double elapsed=uiMs>=0?uiMs:(!restart?(m.time-uiTime)*1000.0:0.);
        uiSite=m.site;uiSanctum=m.sanctum;uiTime=m.time;
        if(!m.sanctum||!c.boss.locked())hud.update(c.life,elapsed,restart,reduceUi);
        else hud.ready=false;
        if(m.sanctum&&c.boss.state!=Guardian::Gone&&stream.resident.boss)
            stream.resident.boss->updateUi(c.boss,elapsed,restart,reduceUi);
        if (j.leaving) stream.request(j.destination,j.duel);
        else if(!j.fade && !j.crossing){
            if(auto p=Crossing::approach(m,j.flags,&j.journal.events,j.link)) stream.request(p->target);
            else stream.abandon();
        }
        if (m.site >= 0 && j.fade >= Journey::span - 6) {
            for (int k = 0; k < width * height; ++k)
                dst[k] = 0xff080814;
            return;
        }
        draw(dst, m, &c, j.wait, !j.book.open(), &j);
        if (!j.book.open()) Scenery::overlay(dst, m, c, j,npcs.gamepad,reduceUi);
        npcs.overlay({dst,0,0,1},j,m,c,reduceUi);
        if(m.site>=0 && !m.sanctum && c.life.alive() && !c.lab.open)
            Prologue::Art::overlay(dst,j,m,npcs.gamepad,reduceUi);
        if(j.crossing){
            // Composite last so neither the HUD nor prompts flash at the cut.
            float u=j.leaving ? float(j.fade-1)/(Crossing::fadeOut-1)
                              : float(j.crossing)/Crossing::fadeIn;
            unsigned alpha=unsigned(184*Motion::ease(u)+.5f);
            unsigned air=lighting.cfg.rooms[Ruins::profileOf(m.site)].fog;
            int other=j.leaving?j.destination:j.origin;
            if(other>=0) air=blend2(air,lighting.cfg.rooms[Ruins::profileOf(other)].fog,128);
            const unsigned veil=blend2(0xff000000,air|0xff000000,34);
            for(int k=0;k<width*height;++k)
                dst[k]=blend2(dst[k],veil,alpha);
        }
    }
    void draw(unsigned *dst, const Motion &source, const Combat *fight = nullptr, int rest = 0, bool showHud = true, const Journey *journey=nullptr) {
        if (!stream.showing(source.site,source.sanctum)) {
            if (live || !stream.prime(source.site,source.sanctum)) return;
        }
        Motion m = source;
        const int intro=Ruins::prologueRoom(m.site);
        float zoom=Room::zoom;
        if(intro>=0){
            const float reveal=journey&&!reduceUi?journey->prologue.camera:0;
            zoom=float(width)/m.cameraW*(1-.12f*reveal);
            const auto &l=Ruins::level(m.site);
            const float vw=width/zoom,vh=height/zoom;
            m.cam=limit(m.cam+(m.cameraW-vw)*.5f+
                        limit(2640-(m.cam+m.cameraW*.5f),-125,125)*reveal,0,fmaxf(0,l.w-vw));
            m.camY=limit(m.camY+(m.cameraH-vh)*.64f-40*reveal,0,fmaxf(0,l.h-vh));
        }
        vivo.advance(m);
        auto *spring=stream.resident.spring.get();
        auto *guardian=stream.resident.boss.get();
        // Widen the view while retaining the original damped follow and room boundaries.
        if (m.site < 0) {
            m.cam = -148 + (m.cam + 148) * (room + 296 - width / zoom) / (room + 296 - width);
            m.camY = m.camY * .78f - 315;
        }
        if (m.sanctum) {
            const float framing=fight&&!reduceUi?fight->boss.camera():0;
            m.cam = -60 + (fight?(fight->boss.x-1380)*.41f*framing:0);
            m.camY = -336 - 76*framing;
        }
        if (fight && fight->shakeLife)
            fight->shakeCamera(m,zoom,reduceUi);
        int cx = int(floorf(m.cam + .5f)), cy = int(floorf(m.camY + .5f));
        const bool pilot = m.site >= 0 && !m.sanctum && Ruins::level(m.site).blockout;
        const bool blockout = pilot && fight && fight->lab.boxes;
        bool lit=false;
        bool enhanced=fight && m.site>=0 && vfx.cfg.quality;
        if(fight)vfx.update({dst,cx,cy,zoom},m,*fight,lighting.cfg);
        gallery.wind=enhanced ? vfx.wind : 0;
        float bell=journey?journey->bellKick/108.f:0;
        gallery.bellAngle=.20944f*bell*bell*sinf((1-bell)*19.f);
        gallery.walker=enhanced ? &m : nullptr;
        if(enhanced)m.wind+=.0028f*vfx.wind;
        const auto edge=journey?journey->edge(m):Journey::Edge{};
        const auto *curve=grading.select(m.site,journey?journey->blendTime():0,Journey::span-6,
                                         journey&&journey->leaving,edge.site,edge.weight);
        if (blockout) {
            curve = nullptr;
            graybox(dst,m,cx,cy);
            Scenery::markers({dst,cx,cy,zoom},m);
        } else if (m.sanctum && guardian && fight) {
            Ink hall{dst,cx,cy,zoom};
            guardian->background(hall,fight->boss);
        } else if (intro>=0) {
            Ink world{dst,cx,cy,zoom};
            curve=nullptr;
            prologueArt.background(world,m,intro);
            prologueArt.scenery(world,m,journey,intro,false,reducedGraphics);
            prologueArt.life(world,m,journey,interactiveArt,intro,reducedGraphics);
        } else if (m.site >= 0) {
            if (sky) {
                free(sky);
                free(dusk);
                sky = dusk = nullptr;
            }
            Ink world{dst,cx,cy,zoom};
            auto &g=gallery;
            {
                g.view=world;
                g.site=m.site;
                g.seconds=m.time;
                if (m.sanctum) {
                    auto &l=Ruins::level(m.site);
                    g.view.cx+=(l.w-2760)/2;
                    g.view.cy+=l.find(Ruins::Floor)->y-900;
                }
                lit=lighting.cfg.quality>0;
                if(lit)lighting.begin(g.view,m.site,m.time,journey?1-Light::smooth(float(journey->blendTime())/(Journey::span-6)):1,
                                       edge.site,edge.weight);
                g.airColor=lighting.pal.fog;
                g.depthFog=lit?lighting.cfg.mist:0;
                unsigned distant=lit?lighting.pal.far:0xffffff;
                if(curve)distant=Grading::modulate(distant,curve->distant);
                g.background(distant,curve?curve->lift:0);
                const bool revised=Lua::panorama(m.site) && !m.sanctum;
                if(revised) {
                    vivo.scenery(g.view,m);
                    lua.scenery(g.view,m);
                    vivo.atmosphere(g.view,m,lua,reducedGraphics);
                }
                else g.compose(m,journey ? &journey->journal.events : nullptr);
                if(lit&&!m.sanctum)Light::Reflection::draw(lighting.cfg,g.view,m.site,m.time);
                g.view=world;
                if(revised) {
                    lua.terrain(world,m);
                    lua.props(world,m,journey,rest);
                    vivo.life(world,m,reducedGraphics,&prologueArt.continuity);
                    if(journey)ropeArt.world(world,m,*journey);
                    if(journey) g.landmarks(journey->journal.events,journey->memory,journey->hatchOpening);
                    Scenery::markers(world,m);
                } else if (m.site==Ruins::Spring) {
                    if (!pilot) decor.draw(g);
                    spring->draw(world,m,stone,rest,true,enhanced);
                    if (!(m.flags & Ruins::Victory))
                        if(auto p=Ruins::level(m.site).find(Ruins::Lift))
                            g.put(35,p->x,p->y,226);
                }
                else {
                    if(!m.sanctum && !pilot) decor.draw(g);
                    g.terrain(m,curve?grading.rooms[Ruins::profileOf(m.site)].soften:0,decor.enabled && !m.sanctum);
                    auto &l=Ruins::level(m.site);
                    if (auto p=l.find(Ruins::Seat)) {
                        props.glow(world,p->x,p->y,rest?155:73);
                        if(m.site!=Ruins::Vigil) props.put(world,"banco_a",p->x,p->y);
                    }
                    if (auto p=l.find(Ruins::Dock))
                        props.put(world,m.flags&Ruins::Ferry?"balsa_ativa":"balsa_travada",p->x,p->y);
                    if(journey&&!m.sanctum)
                        g.landmarks(journey->journal.events,journey->memory,journey->hatchOpening);
                    Scenery::markers(world,m);
                }
            }
        } else {
            if (!sky && !labArt()) {
                memset(dst, 0, width * height * 4);
                return;
            }
            int off = 48 + int(m.cam * .25f + .5f), row = int(246 + (m.camY + 315) * .45f);
            for (int i = 0; i < height; i++)
                memcpy(dst + i * width, (m.arena ? dusk : sky) + bw * (row + i) + off, width * 4);
            if (m.arena) {
                Ink court{dst, cx, cy, zoom};
                for (int j = 0; j < 14; j++) {
                    int X = j * 396 + 78 - int(cx * .79f), Y = 70 + (j * 89) % 264 - cy;
                    if (X < -90 || X > 3000)
                        continue;
                    for (int k = -1; k <= 1; k += 2) {
                        court.line(X + k * 13, 0, X + k * 13, Y - 44, 0x25182c, 245, 1);
                        court.line(X, Y + 32, X + k * 12, Y + 136, 0xc57555, 196);
                    }
                    court.diamond(X, Y, 41, 86, 0x23192a);
                    court.diamond(X, Y, 34, 72, 0xaf754e);
                    court.diamond(X, Y, 30, 67, 0x431e36);
                    const bool tide = j % 2 == 0;
                    court.diamond(X, Y, 17, 50, tide ? 0x60f4dc : 0xffb658);
                    court.diamond(X, Y, 9, 30, 0xffecac);
                    for (int k = 1; k < 5; k++)
                        court.disc(X, Y, k * 21, tide ? 0x70efed : 0xffb151, 10);
                    court.diamond(X, Y + 145, 5, 16, 0xe5a059);
                }
                for (int j = 0; j < 93; j++) {
                    float u = m.time * .43f + j;
                    int X = (j * 337) % 5100 - cx + int(48 * cosf(u));
                    int Y = (j * 601) % 1200 - 360 - cy + int(47 * sinf(u));
                    court.diamond(X, Y, 2 + j % 2, 4 + j % 5, 0xffdf9a, int(131 + 84 * sinf(3 * u)));
                }
            }
            for (auto b : m.layout()) {
                int x = b.x - cx, y = b.y - cy;
                if (x + b.w <= 0 || x >= width / zoom || y >= height / zoom)
                    continue;
                if (b.x < 0 || b.x >= room) {
                    box(dst, x, 0, b.w, height / zoom, 0x1e2a38);
                    continue;
                }
                box(dst, x, y, b.w, b.h, 0x18212e);
                box(dst, x, y, b.w, 6, 0xc6b590);
                box(dst, x, y + 6, b.w, 11, 0x435160);
                box(dst, x, y + 20, b.w, 2, 0x927e60);
                for (int k = 0; k < b.w; k += 102) {
                    int span = (b.w - k < 102 ? b.w - k : 102);
                    box(dst, x + k, y + 3, 2, 14, 0x303545);
                    box(dst, x + k + 2, y + 26, span - 3, 17, 0x263143);
                    if (b.h > 55) {
                        box(dst, x + k + 4, y + 48, span - 8, b.h - 48, 0x202938);
                        box(dst, x + k + 6, y + 48, span - 12, b.h - 48, 0x151e2b);
                    }
                }
                if (m.arena) {
                    Ink frieze{dst, cx, cy, zoom};
                    box(dst, x, y + 11, b.w, 390, 0x211a2c);
                    for (int k = 0; k < b.w; k += 204) {
                        int X = x + k + 102;
                        if (X < -130 || X > 3010)
                            continue;
                        frieze.diamond(X, y + 46, 102, 38, 0x38273a);
                        frieze.diamond(X, y + 46, 84, 32, 0x211b2c);
                        frieze.diamond(X, y + 46, 13, 22, 0x815448);
                        frieze.diamond(X, y + 46, 7, 16, 0x3a2530);
                        for (int d = -1; d <= 1; d += 2) {
                            frieze.line(X + d * 95, y + 59, X, y + 110, 0x714640, 188);
                            frieze.line(X + d * 95, y + 64, X, y + 119, 0x654646, 152);
                            frieze.line(X + d * 90, y + 84, X + d * 90, y + 405, 0x573847, 152, 1);
                        }
                        frieze.diamond(X, y + 118, 6, 23, 0xb07654);
                    }
                }
                if (b.ledge)
                    box(dst, x + 10, y + b.h, b.w - 20, 4, 0x384759);
                if (m.grounded && m.y == b.y && m.overlap(b)) {
                    for (int j = 0; j < 5; ++j) {
                        int radius = 65 - j * 6;
                        int start = int(m.x) - cx - radius, end = start + radius * 2;
                        if (start < x)
                            start = x;
                        if (end > x + b.w)
                            end = x + b.w;
                        box(dst, start, y + j, end - start, 1, 0x635950);
                    }
                }
            }
        }
        // Dust remains in world space while the camera follows the character.
        if(!enhanced)for (const auto &p : m.dust)
            if (p.life > 0) {
                float life = p.life / p.duration;
                float radius = zoom * p.radius * (.4f + .6f * life);
                int alpha = int(200 * life);
                unsigned color = p.radius > 4 ? 0xfff4ddb5 : 0xffece8d9;
                int u = screen(int(p.x) - cx), v = screen(int(p.y) - cy);
                for (int j = -int(radius); j <= int(radius); j++) {
                    int r = int((radius - abs(j)) * 1.45f);
                    int Y = v + j;
                    if (Y < 0 || Y >= height)
                        continue;
                    for (int i = -r; i <= r; ++i) {
                        int X = u + i - j * (p.vx > 0 ? 1 : -1);
                        if (X >= 0 && X < width) {
                            auto &pixel = dst[Y * width + X];
                            pixel = blend2(pixel, color, alpha);
                        }
                    }
                }
            }
        if(journey&&!m.sanctum&&journey->interactives.site==m.site){
            const auto &state=journey->interactives;
            interactiveArt.draw({dst,cx,cy,zoom},state);
            const auto &event=state.event;
            if(!event.valid)interactiveEffect=0;
            if(enhanced&&event.valid&&interactiveEffect!=event.sequence){
                interactiveEffect=event.sequence;
                float dust=Interactive::profiles[event.type].dust;
                if(event.breaking&&dust>0){
                    unsigned tone=event.type==Interactive::archiveWall?0xead4af:event.type==Interactive::gardenWall?0xaba878:0xc2b3c2;
                    vfx.burst(Vfx::Step,3+int(10*dust),event.x,event.y,Vfx::Fan,1.1f,
                              event.direction>0?-.7f:pi+.7f,150,tone);
                }
            }
        }
        if (journey) {
            Scenery::abilityMarkers({dst,cx,cy,zoom},m,*journey);
            if (!journey->discovery) abilityEffect = 0;
            if (enhanced && journey->discovery && abilityEffect != journey->discoverySerial) {
                abilityEffect = journey->discoverySerial;
                vfx.burst(Vfx::Lume,9,m.x,m.y-150,Vfx::Ring,88,0,117,0x90ffe3);
            }
        }
        if(enhanced&&!blockout)vfx.draw(m,*fight,false,0xffffff);
        if(lit) {
            Light::Point pulse{};
            if (m.sanctum && fight && !reducedGraphics) {
                const auto &boss = fight->boss;
                const float flare = boss.arenaFlare();
                if (flare > .06f)
                    pulse = {m.site, int(boss.x + (boss.face * 74)), int(boss.y) - 285, 540,
                             boss.opening() > .4f ? 0xffa06cu : 0xa3eee6u, flare * .55f, 2, .36f};
            }
            if(journey && journey->memory && !m.sanctum){
                float t=float(Special::duration-journey->memory)/Special::duration;
                pulse={m.site,3440,2580,710,0xa9bcff,
                       .46f*Motion::ease(t*7)*Motion::ease((1-t)*4),2.35f,.21f};
            }
            lighting.apply(m, reducedGraphics ? nullptr : curve, pulse.r ? &pulse : nullptr,journey ? &journey->journal.events : nullptr);
        } else if(curve&&!reducedGraphics) Light::System::gradeOnly(dst,*curve);
        unsigned ambient=curve?curve->character:intro>=0?
                        blend2(0xffffffff,Prologue::compositions[intro].ambient|0xff000000,37)&0xffffff:0xffffff;
        npcs.world({dst,cx,cy,zoom},m,journey,ambient);
        if (!fight) {
            actor.draw(dst, m, {}, zoom,1,ambient);
            return;
        }
        Ink ink{dst, cx, cy, zoom};
        if (m.sanctum) {
            guardian->draw(ink, fight->boss, fight->lab.boxes);
        }
        else if (m.site>=0 && journey)
            fauna.draw(ink,m,journey->wild,combatArt,vfx.cfg.quality,fight->lab.boxes,
                       intro>=0?prologueArt.images+Prologue::intro_sentinela_idle_00:nullptr);
        else if (m.site<0)
            for (auto &t : fight->targets)
                ink.gong(t);
        if (fight->action.kind != Cut::None)
            m.face = fight->action.direction;
        else if (fight->evading())
            m.face = fight->dodgeFace;
        bool inRegion = m.site >= 0;
        {
            ink.spectral(m);
            float actorScale = Attacks::visualScale(m.site);
            ink.trail(*fight);
            combatArt.draw(ink,m,*fight,vfx.cfg.quality,lighting.cfg,true);
            if (inRegion && m.grounded)
                Nascente::lightPool(ink, ink.project(m.x - ink.cx), ink.project(m.y - ink.cy), 60, 10, 0xff070b18, 185);
            if(intro>=0 && openingPose>=0)prologueArt.wake(ink,m,openingPose);
            else if(!journey||!ropeArt.actor(ink,m,journey->rope,ambient,&journey->heroAnimation))lua.hero(actor,ink,m,*fight,journey ? &journey->heroAnimation : nullptr,actorScale,ambient,source.face);
            Hud::petals(ink, m, fight->life);
            ink.recoil(m);
            if (combatArt.ready && vfx.cfg.quality)
                combatArt.draw(ink,m,*fight,vfx.cfg.quality,lighting.cfg,false);
            else {
                ink.perfectStep(m,*fight);
                ink.effects(*fight,enhanced);
            }
            if(enhanced)vfx.draw(m,*fight,true,ambient);
        }
        gallery.tint=lit?lighting.pal.near:0xffffff;
        if(curve)gallery.tint=Grading::modulate(gallery.tint,curve->foreground);
        if(inRegion&&!blockout&&!m.sanctum) {
            if(intro>=0)prologueArt.scenery(ink,m,journey,intro,true,reducedGraphics);
            else if (Lua::panorama(m.site)) vivo.foreground(ink,m,reducedGraphics);
            else gallery.foreground(m);
        }
        gallery.tint=0xffffff;
        gallery.walker=nullptr;
        ink.debug(m, *fight);
        ink.zoom = 1;
        if (m.sanctum)
            guardian->overlay(ink, fight->boss);
        if (m.site < 0 && m.sanctum && fight->boss.state == Guardian::Gone) {
#ifdef PS4
            ink.text(825, 60, "L3 - REINICIAR", 0xffefbe);
#else
            ink.text(835, 60, "R - REINICIAR", 0xffefbe);
#endif
        }
        if (showHud && (!m.sanctum || !fight->boss.locked()))
            hud.draw(ink, fight->life, inRegion, &m, npcs.gamepad);
        ink.panel(fight->lab, fight->life);
    }
};
