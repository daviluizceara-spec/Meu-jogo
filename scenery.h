#pragma once
#include "journey.h"
#include "ink.h"
#include "ui_animation.h"
#include "nascente.h"

struct Scenery {
    static void rect(unsigned *dst, int x, int y, int w, int h, unsigned c) {
        int end = x + w < width ? x + w : width, base = y + h < height ? y + h : height;
        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;
        if (x >= end)
            return;
        for (; y < base; ++y) {
            auto row = dst + y * width;
            for (int i = x; i < end; i++)
                row[i] = 0xff000000 | c;
        }
    }
    static void draw(Ink ink, const Motion &m) {
        using namespace Ruins;
        unsigned *fb = ink.buf;
        const unsigned palettes[] = {0x446677, 0x595576, 0x496175, 0x36475f, 0x715965,
                                     0x316571, 0x446956, 0x714956, 0x645976, 0x54455f};
        unsigned tint = palettes[profileOf(m.site)] | 0xff000000;
        int cx = ink.cx, cy = ink.cy;
        auto box = [&](int x, int y, int w, int h, unsigned c) {
            int u=ink.project(x),v=ink.project(y);
            rect(fb,u,v,ink.project(x+w)-u,ink.project(y+h)-v,c);
        };
        for (int y = 0; y < height; y++) {
            int k = abs(y - height / 2);
            unsigned c = blend2(0xff172130, tint, 225 - k / 4);
            rect(fb, 0, y, width, 1, c);
        }
        // Reference grid stays in world space, behind the walkable edges.
        unsigned grid = blend2(0xff182230, tint, 122);
        for (int x = (cx / 240) * 240; x < cx + 2880; x += 240)
            rect(fb, ink.project(x - cx), 0, 1, height, grid);
        for (int y = (cy / 240) * 240; y < cy + 1620; y += 240)
            rect(fb, 0, ink.project(y - cy), width, 1, grid);
        if (!m.sanctum) {
            auto &room = level(m.site);
            for (int i = 0; i < room.n; ++i) {
                auto &p = room.points[i];
                if (p.kind != Landmark && p.kind != Hint && p.kind != Lift)
                    continue;
                int x = p.x - cx, y = p.y - cy;
                if (x < -1000 || x > 3880 || y < -300 || y > 3020)
                    continue;
                unsigned shade = blend2(tint, 0xff132031, 145);
                unsigned glint = blend2(tint, 0xffb7d9d4, 89);
                if (p.kind == Lift) {
                    for (int sign : {-1, 1})
                        box(x + sign * 103, y - 895, 9, 895, shade);
                    ink.disc(x, y - 785, 103, shade, 255, 14);
                    ink.disc(x, y - 785, 39, glint, 160, 9);
                } else if (m.site == Canal) {
                    for (int a = -5; a <= 5; ++a) {
                        int u = x + a * 49;
                        box(u, y - 1240, 22, 1240, shade);
                        for (int k = 0; k < 4; ++k)
                            box(u, y - 1240 + (int(m.time * 180) + a * a * 71 + k * 310) % 1240, 5, 70,
                                glint);
                    }
                } else if (m.site == Bridge || m.site == Shrine) {
                    for (int d : {-1, 1}) {
                        box(x + d * 455 - 30, y - 320, 60, 600, shade);
                        ink.line(x + d * 455, y - 320, x, y - 679, shade, 230, 24);
                        ink.line(x + d * 412, y - 303, x, y - 627, glint, 144, 3);
                    }
                    if (m.site == Shrine)
                        ink.diamond(x, y - 455, 54, 102, glint, 160);
                } else if (m.site == Garden) {
                    for (int d : {-1, 1})
                        for (int k = 0; k < 4; ++k) {
                            ink.line(x, y - 98 * k, x + d * (210 + k * 101), y - 690 - k * 90, shade, 240,
                                     12);
                            ink.diamond(x + d * (210 + k * 101), y - 690 - k * 90, 43, 81, glint, 109);
                        }
                } else if (m.site == Choir || m.site == Archive) {
                    for (int a = -4; a <= 4; ++a) {
                        int h = 880 - abs(a) * 124;
                        box(x + a * 96 - 32, y - h, 64, h, shade);
                        box(x + a * 96 - 36, y - h, 72, 9, glint);
                        if (m.site == Archive)
                            for (int k = 0; k < 5; ++k)
                                box(x + a * 96 - 32, y - h + 30 + k * 59, 64, 9, tint);
                    }
                } else if (m.site == Vigil || m.site == Bell) {
                    box(x - 5, y - 1300, 10, 830, shade);
                    ink.disc(x, y - 340, 144, shade, 206, 14);
                    ink.diamond(x, y - 340, 67, 112, glint, 120);
                    ink.diamond(x, y - 340, 47, 86, shade, 255);
                } else {
                    for (int sign : {-1, 1})
                        ink.line(x + sign * 240, y - 670, x, y - 272, shade, 206, 13);
                    ink.disc(x, y - 268, 55, glint, 130, 8);
                }
            }
        }
        for (auto b : m.layout()) {
            int x = b.x - cx, y = b.y - cy;
            if (x + b.w < 0 || x >= 2880 || y + b.h < 0 || y >= 1620)
                continue;
            if (b.ledge) {
                box(x, y, b.w, b.h, 0x594f50);
                box(x, y, b.w, 6, 0xffcf82);
                for (int k = 15; k < b.w - 5; k += 45)
                    box(x + k, y + 8, 10, 4, 0xc6a676);
                continue;
            }
            box(x, y, b.w, b.h, 0x152232);
            // Do not draw a walkable lip inside a merged mass.
            int end = b.x + b.w, from = b.x;
            while (from < end) {
                int until = end, next = from;
                for (auto prev : m.layout())
                    if (!prev.ledge && prev.y + prev.h == b.y) {
                        if (prev.x <= from && prev.x + prev.w > next)
                            next = prev.x + prev.w;
                        if (prev.x > from && prev.x < until)
                            until = prev.x;
                    }
                if (next > from) {
                    from = next;
                    continue;
                }
                box(from - cx, y, until - from, 7, 0xb4d4d9);
                box(from - cx, y + 7, until - from, 8, 0x416577);
                from = until;
            }
        }
        markers(ink,m,false);
    }
    static void markers(Ink ink, const Motion &m, bool markersOnly=true) {
        using namespace Ruins;
        if (m.sanctum) return;
        int cx=ink.cx,cy=ink.cy;
        auto box = [&](int x, int y, int w, int h, unsigned c) {
            int u=ink.project(x),v=ink.project(y);
            rect(ink.buf,u,v,ink.project(x+w)-u,ink.project(y+h)-v,c);
        };
        auto &l = level(m.site);
        for (int k = 0; k < l.n; k++) {
            auto &p = l.points[k];
            int x = p.x - cx, y = p.y - cy;
            if (x < -240 || x > 3120 || y < 0 || y > 2220)
                continue;
            unsigned col = 0x77f3d4;
            if (markersOnly && p.kind == Dock) continue;
            if (p.kind == Dock) {
                unsigned light = (m.flags & Ferry) ? col : 0xeab178;
                for (int d : {-1, 1}) {
                    ink.line(x, y - 25, x + d * 83, y - 25, light, 230, 5);
                    ink.line(x + d * 83, y - 25, x + d * 119, y - 64, light, 230, 5);
                    ink.line(x, y - 190, x + d * 61, y - 94, light, 210, 3);
                }
                box(x - 4, y - 212, 8, 180, light);
                ink.disc(x, y - 227, 18, light, 244, (m.flags & Ferry) ? 0 : 5);
                continue;
            }
            if (p.kind == Lift || p.kind == Balcony) {
                unsigned light = m.flags & Victory ? col : 0xf09673;
                box(x - 106, y - 20, 212, 20, light);
                for (int d : {-1, 1}) {
                    box(x + 97 * d - 5, y - 215, 10, 192, light);
                    ink.line(x, y - 155, x + 44 * d,
                             y - (m.flags & Victory ? (p.kind == Lift ? 108 : 202) : 155), light, 235, 5);
                }
                continue;
            }
            if (p.kind == Crest) {
                if (!(m.flags & Plume)) {
                    ink.diamond(x, y - 121, 45, 90, 0xffb5ef);
                    ink.diamond(x, y - 121, 24, 61, 0xfff6d9);
                }
                continue;
            }
            if (p.kind == Chimes || p.kind == BellStep) {
                if (m.flags & Chime)
                    continue;
                ink.line(x, y - 188, x, y - 84, 0xfbc877, 210, 3);
                ink.disc(x, y - 103, 32, 0xffcf87, 255, 5);
                for (int a = 0; a < p.id; ++a)
                    ink.diamond(x + (2 * a + 1 - p.id) * 17, y - 208, 9, 11, 0xffdeac);
                if (!p.id)
                    box(x - 72, y - 18, 144, 18, 0xe4a665);
                continue;
            }
            if (p.kind == Launch || p.kind == Landing) {
                if (m.flags & Wind)
                    continue;
                for (int k = 0; k < 2; ++k) {
                    int u = x + 43 * k - 25;
                    for (int d : {-1, 1})
                        ink.line(u, y - 85, u - 33, y - 85 + d * 38, 0xffcc77, 220, 5);
                }
                box(x - 84, y - 17, 168, 17, 0xe3a568);
                continue;
            }
            if (p.kind == Crystal || p.kind == Resonator) {
                bool high = p.kind == Resonator;
                if (m.flags & (high ? Echo : Glass))
                    continue;
                int v = y - (high ? 325 : 134);
                if (high) {
                    box(x - 3, v - 250, 6, 229, 0x43637c);
                    ink.disc(x, v, 45, 0xc798ef, 175, 6);
                    for (int d : {-1, 1})
                        ink.line(x, v + 80, x + d * 29, v + 111, 0xe4c0ff, 196, 3);
                } else {
                    for (int d : {-1, 1})
                        ink.diamond(x + 31 * d, v + 25, 24, 51, 0xcf98fc, 195);
                }
                ink.diamond(x, v, 22, 45, 0xf5cdff, 212 + int(41 * sin(m.time * 5)));
                continue;
            }
            if (p.kind == Exit || p.kind == Hint) continue;
            if (markersOnly && p.kind == Seat) continue;
            if (p.kind == Seat) {
                box(x - 86, y - 73, 172, 16, col);
                box(x - 63, y - 57, 18, 57, 0x243745);
                box(x + 45, y - 57, 18, 57, 0x243745);
                ink.disc(x, y - 125, 25, col, 220, 4);
            } else if (p.kind == Lever || p.kind == Objective || p.kind == Throne) {
                col = p.kind == Throne ? 0xff8860 : 0xffcd7d;
                box(x - 50, y - 18, 100, 18, col);
                if (p.kind == Lever) {
                    ink.line(x, y - 12, x + 48, y - 103, col, 256, 6);
                    ink.disc(x + 48, y - 103, 16, col);
                } else {
                    int tall = p.kind == Throne ? 310 : 182;
                    box(x - 11, y - tall, 22, tall, 0x2a2634);
                    ink.diamond(x, y - tall, 53, 68, col);
                    ink.diamond(x, y - tall, 38, 50, 0x232639);
                    ink.diamond(x, y - tall, 12, 21, col);
                }
            } else if (p.kind == Relic || p.kind == Font) {
                if (p.kind == Relic)
                    col = 0xffb5ff;
                for (int a = 0; a < 3; a++)
                    ink.diamond(x, y - 65 - 51 * a + int(sin(m.time * 3) * 11), 14, 22, col, 240 - a * 38);
            }
        }
    }
    static void abilityGlyph(Ink ink,int x,int y,Abilities::Mask power,int alpha) {
        constexpr unsigned aqua=0x81dace;
        ink.diamond(x,y,30,34,0x162431,alpha);
        ink.line(x-27,y,x,y-31,0xa99263,alpha);
        ink.line(x,y-31,x+27,y,0xa99263,alpha);
        ink.line(x+27,y,x,y+31,0xa99263,alpha);
        ink.line(x,y+31,x-27,y,0xa99263,alpha);
        auto stroke = [&](int a,int b,int c,int d,unsigned color=0xf3e1bd) {
            ink.line(x+a,y+b,x+c,y+d,color,alpha);
        };
        if (power == Abilities::Dash || power == Abilities::DoubleDash || power == Abilities::Wind) {
            stroke(-14,6,14,-6,aqua);stroke(-10,-1,14,-6);stroke(5,5,14,-6);
            if (power != Abilities::Dash) stroke(-11,13,10,7,aqua);
        } else if (power == Abilities::Wall) {
            stroke(-8,-15,-8,14);stroke(-5,11,13,-8,aqua);stroke(1,-8,13,-8);stroke(13,-8,13,4);
        } else if (power == Abilities::Vertical || power == Abilities::Pogo) {
            int sign = power == Abilities::Vertical ? 1 : -1;
            stroke(-12,12*sign,12,-12*sign);stroke(1,-12*sign,12,-12*sign,aqua);
            stroke(12,-12*sign,12,-1*sign,aqua);stroke(-11,4*sign,-4,11*sign);
        } else {
            ink.diamond(x,y,10,17,aqua,alpha);
            ink.diamond(x,y+3,5,8,0x162431,alpha);
            stroke(-15,0,-10,0);stroke(10,0,15,0);
        }
    }
    static void abilityCard(unsigned *dst,const Journey &j,bool reduced) {
        const auto *item = Abilities::definition(j.revealed);
        if (!item || j.discovery <= 0) return;
        float envelope = UiAnim::envelope(j.discovery,388,37,48,reduced);
        int alpha = int(245*envelope);
        const int y = 116 + (reduced ? 0 : int((1-envelope)*17));
        Interface::Canvas u{dst};
        for(int row=0;row<136;++row){
            float shade=Motion::ease(std::min(row,135-row)/31.f);
            u.rect(502,y+row,916,1,Interface::night,int(alpha*.79f*shade));
        }
        u.stamp(Interface::Filigree,960,y+133,alpha);
        abilityGlyph({dst,0,0,1},575,y+69,item->power,alpha);
        u.text(Interface::Small,629,y+45,"DESCOBERTA",Interface::bronze,0,alpha);
        u.text(Interface::Menu,629,y+82,item->name,Interface::bright,0,alpha);
        u.text(Interface::Small,629,y+112,item->description,Interface::ivory,0,alpha);
    }
    static void abilityMarkers(Ink world,const Motion &m,const Journey &j) {
        if (m.site < 0 || m.sanctum) return;
        for (const auto &d : Progression::discoveries) {
            if (d.site != m.site || (j.known() & d.power)) continue;
            if (const auto *point = d.anchor()) {
                const int x = point->x-world.cx, y = point->y-world.cy-90;
                int alpha = int(173+27*sinf(m.time*2.8f));
                abilityGlyph(world,x,y,d.power,alpha);
            }
        }
    }
    static void overlay(unsigned *dst, const Motion &m, const Combat &c, const Journey &j, bool gamepad=false,bool reduced=false) {
        using namespace Ruins;
        if (m.site < 0)
            return;
        Ink ui{dst, 0, 0, 1};
        if (!m.sanctum && !c.lab.open && !j.fade) {
            auto &l = level(m.site);
            if(j.banner>0 && !j.toast && !j.timer && !j.discovery && j.book.notice<=0){
                int a=int(255*UiAnim::envelope(j.banner,216,46,48,reduced));
                Interface::Canvas u{dst};
                u.dy=reduced?0:int((255-a)*.042f);
                u.banner(115,m.site==world().start&&j.visits.size()==1?world().regions[l.region].name.c_str():l.name,a);
            }
            if (j.timer) {
                bool bells = l.find(Chimes);
                int total = bells ? j.bellTime : j.flightTime;
                auto goal = bells ? l.find(BellStep, j.note + 1) : l.find(Landing);
                if (goal) {
                    Ink worldInk{dst, 0, 0, 2.f / 3};
                    worldInk.disc(int(goal->x - m.cam), int(goal->y - m.camY) - 102, 75, 0x9bf8ee, 200, 5);
                }
                rect(dst, 774, 50, 372, 67, 0x122030);
                rect(dst, 774, 109, 372 * j.timer / total, 8, 0xffc578);
                if (bells) {
                    for (int a = 0; a < 3; a++)
                        ui.diamond(890 + 70 * a, 80, 11, 18, a < j.note ? 0x74f9c7 : 0x977e60);
                } else
                    ui.text(852, 69, "DASH NO AR", 0xffe8c1);
            } else if (!j.discovery && j.toast && j.message) {
                Interface::Canvas{dst}.banner(104,j.message,int(255*UiAnim::envelope(j.toast,j.toastSpan,30,32,reduced)));
            }
            abilityCard(dst,j,reduced);
            const char *hint = nullptr;
            auto p = j.near(m);
            bool key = false;

            if (!c.life.alive())
                hint = nullptr;
            else if (j.notice && j.failed)
                hint = "Falha ao salvar";
            else if (j.wait)
                hint = "Descansando";
            else if (auto *d = j.nearAbility(m)) {
                hint = d->prompt;
                key = true;
            } else if (p) {
                key = true;
                switch (p->kind) {
                case Dock:
                    if (m.flags & Ferry)
                        hint = m.site == Spring ? "Balsa para a Vigília" : "Balsa para a Nascente";
                    else if (m.site == Vigil)
                        hint = "Ligar balsa da Nascente";
                    else {
                        hint = "Balsa parada na Vigília";
                        key = false;
                    }
                    break;
                case Lift:
                    key = m.flags & Victory;
                    hint = key ? "Subir ao reservatório" : "Selo do Guardião";
                    break;
                case Balcony:
                    hint = "Descer à Nascente";
                    break;
                case Crest:
                    hint = "Pluma de Pedra";
                    break;
                case Chimes:
                    hint = j.timer ? nullptr : "Ativar três sinos";
                    break;
                case Launch:
                    hint = j.timer ? nullptr : "Voo sobre a fenda";
                    break;
                case Seat:
                    hint = l.prologue>=0 && j.prologue.hint==Prologue::Rest && j.prologue.opacity?nullptr:"Descansar";
                    break;
                case Relic:
                    hint = l.prologue==1?"Recolher bolsa":"Pena do Jardim";
                    break;
                case Font:
                    hint = "Repor Lume";
                    break;
                case Lever:
                    hint = "Abrir atalho";
                    break;
                case Objective:
                    hint = "Soltar presilha";
                    break;
                case Throne:
                    hint = "Enfrentar o Guardião";
                    break;
                default:
                    break;
                }
            }
            if (!hint && m.site == Steps && !m.knows(Abilities::Dash)) {
                auto exit = l.find(Exit,10);
                if (exit && fabsf(m.x-exit->x)<370 && fabsf(m.y-exit->y)<560)
                    hint = "A fenda requer o Passo da Corrente";
            }
            if (j.notice && !j.failed)
                Interface::Canvas{dst}.hint(width-200,102,nullptr,"Salvo");
            if (hint) {
                const int y=m.y-m.camY>1260?196:960;
                Interface::Canvas{dst}.hint(960,y,key?(gamepad?"Cima":"E"):nullptr,hint);
            }
        }
        if (j.fade && !j.crossing) {
            int a = int(256 * Motion::ease(float(j.fade) / (j.span - 6)));
            for (int k = 0; k < width * height; k++)
                dst[k] = blend2(dst[k], 0xff080814, a);
        }
    }
};
