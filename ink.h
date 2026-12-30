#pragma once
#include "interface.h"
struct Ink {
    unsigned *buf;
    int cx, cy;
    float zoom = 1;
    void pixel(int x, int y, unsigned col, int alpha = 256) {
        screenPixel(project(x), project(y), col, alpha);
    }
    int project(int v) const { return int(floorf(v * zoom + .5f)); }
    void screenPixel(int x, int y, unsigned col, int alpha) {
        if (unsigned(x) >= width || unsigned(y) >= height || alpha <= 0)
            return;
        auto &dest = buf[y * width + x];
        dest = blend2(dest, col | 0xff000000, alpha);
    }
    void disc(int x, int y, int r, unsigned col, int opacity = 256, int rim = 0) {
        if (x + r < 0 || x - r >= width / zoom || y + r < 0 || y - r >= height / zoom)
            return;
        x = project(x);
        y = project(y);
        r = project(r);
        rim = project(rim);
        for (int j = -r; j <= r; ++j) {
            int span = int(sqrtf(float(r * r - j * j)));
            int hole = (rim && abs(j) < r - rim) ? int(sqrtf(float((r - rim) * (r - rim) - j * j))) : -1;
            for (int i = -span; i <= span; i++)
                if (abs(i) > hole)
                    screenPixel(x + i, y + j, col, opacity);
        }
    }
    void line(int x, int y, int u, int v, unsigned col, int alpha = 256, int thick = 0) {
        int count = 1 + abs(u - x) + abs(v - y);
        for (int k = 0; k <= count; k++) {
            int i = x + (u - x) * k / count, j = y + (v - y) * k / count;
            if (thick)
                disc(i, j, thick, col, alpha);
            else
                pixel(i, j, col, alpha);
        }
    }
    void diamond(int x, int y, int w, int h, unsigned c, int a = 256) {
        x = project(x);
        y = project(y);
        w = project(w);
        h = project(h);
        if (!h)
            return;
        for (int j = -h; j <= h; ++j) {
            int r = w * (h - abs(j)) / h;
            for (int i = -r; i <= r; i++)
                screenPixel(x + i, y + j, c, a);
        }
    }
    void gong(const Target &t) {
        int x = int(t.x) - cx, y = int(t.y) - cy;
        if (x < -90 || x > width / zoom + 90)
            return;
        for (int a = -1; a <= 1; a += 2) {
            line(x + a * 21, -10, x + a * 21, y - 37, 0x252d3a, 256, 1);
            line(x + a * 20, 0, x + a * 20, y - 38, 0xb69a69);
            diamond(x + a * 21, y - 71, 5, 12, 0x283040);
            diamond(x + a * 21, y - 71, 2, 7, 0xe1c091);
        }
        disc(x, y, 49, 0x151d29);
        disc(x, y, 46, 0xc59c6a);
        disc(x, y + 2, 44, 0x61473c);
        disc(x, y, 40, 0x202535);
        disc(x, y, 35, 0xe1bd86, 215, 1);
        for (int i = 0; i < 12; i++) {
            float a = i * pi / 6;
            disc(x + int(43 * cosf(a)), y + int(43 * sinf(a)), 2, 0xfce3aa);
        }
        diamond(x, y, 18, 32, 0xe3bf85);
        diamond(x, y, 15, 26, 0x313949);
        diamond(x, y, 30, 10, 0xe3bf85);
        disc(x, y, 14, 0x161f2a);
        diamond(x, y, 7, 12, 0x98ebe5);
        diamond(x, y, 3, 7, 0xf6ffff);
        if (t.flash) {
            disc(x, y, 46, 0xffffdd, 7 * t.flash);
            disc(x, y, 48 + (24 - t.flash) * 2, 0xffedba, t.flash * 8, 2);
        }
    }
    // Paint the brush profile between recorded blade poses, in order from dry tail to wet edge.
    // The thin contact edge uses the same blade tip as the narrow-phase test.
    void trail(const Combat &fight) {
        const auto &cut = fight.action;
        const auto &history = fight.trail;
        if (cut.kind == Cut::None || cut.tick < cut.timing().first || history.count < 2)
            return;
        constexpr unsigned pigments[][3] = {
            {0x27676c,0x69d2c4,0xfff4ce}, {0x315e69,0x57c4b9,0xf4f5d2},
            {0x325379,0x75b5ce,0xe9f5ec}, {0x31677e,0x75c8cc,0xf6f7dd},
            {0x76505c,0xd59a78,0xffedc6}, {0x685452,0xcba579,0xfff0cd},
            {0x5e4e69,0xbd9a98,0xffe8ca}, {0x735745,0xd9ab79,0xffefcb},
            {0x3e586f,0x93bacb,0xe5f6ef}, {0x8a644f,0xe7b983,0xffefbe},
            {0x446b69,0xa4dbce,0xfff5d3}
        };
        static_assert(sizeof pigments / sizeof *pigments == Attacks::Styles,"A pigment set per sword style");
        constexpr float dryEdge[] = {.64f,.58f,.61f,.55f,.51f,.54f,.49f,.47f,.52f,.48f,.51f,.46f};
        constexpr float glaze[] = {.79f,.75f,.78f,.74f,.72f,.75f,.72f,.69f,.73f,.72f,.75f,.70f};
        const auto &tones = pigments[cut.style()];
        const int span = cut.timing().trail;
        auto projectPoint = [&](Blade b,float r) {
            return Vec{(mix(b.grip.x,b.tip.x,r)-cx)*zoom,(mix(b.grip.y,b.tip.y,r)-cy)*zoom};
        };
        auto fill = [&](Blade a, Blade b, float an, float af, float bn, float bf, unsigned tone,int opacity) {
            if (opacity <= 0) return;
            Vec pts[] = {projectPoint(a,an),projectPoint(a,af),projectPoint(b,bf),projectPoint(b,bn)};
            float top = pts[0].y, bottom = pts[0].y;
            for (auto p:pts) {
                top = fminf(top,p.y);
                bottom = fmaxf(bottom,p.y);
            }
            for (int y = int(ceilf(fmaxf(-.5f,top-.5f))); y < height && y+.5f < bottom; ++y) {
                float xs[4];
                int n = 0;
                for (int k = 0; k < 4; ++k) {
                    Vec l = pts[k], r = pts[(k+1)%4];
                    if ((l.y > y+.5f) == (r.y > y+.5f)) continue;
                    xs[n++] = mix(l.x,r.x,(y+.5f-l.y)/(r.y-l.y));
                }
                // When a pivot crosses itself, fill each interior span separately.
                if (n < 2) continue;
                if (n == 2 && xs[0] > xs[1]) std::swap(xs[0],xs[1]);
                if (n == 4) std::sort(xs,xs+4);
                unsigned *row = buf + y * width;
                for (int i=0;i<n;i+=2) {
                    if (i+1 >= n || xs[i+1] < 0 || xs[i] >= width) continue;
                    int left = int(ceilf(fmaxf(-.5f,xs[i]-.5f)));
                    int right = int(ceilf(fminf(width,xs[i+1]-.5f)));
                    unsigned color = tone | 0xff000000;
                    for (int x=left;x<right;++x) row[x]=blend2(row[x],color,opacity);
                }
            }
        };
        for (unsigned i = history.count-1; i>0; --i) {
            auto a = history.age(i), b = history.age(i-1);
            int age = cut.tick - b.tick;
            if (age >= span) continue;
            float t = float(age)/span;
            float feather = Motion::ease(1-t);
            float coverage = .36f+.64f*Motion::ease((b.tick-cut.timing().first)/4.f);
            int ai=a.tick%12, bi=b.tick%12;
            float aedge=1-.08f*t, bedge=1-.06f*t;
            float aroot=mix(.90f,dryEdge[ai],feather), broot=mix(.90f,dryEdge[bi],feather);
            fill(a.blade,b.blade,aroot,aedge,broot,bedge,tones[0],int(110*feather*coverage));
            fill(a.blade,b.blade,mix(.92f,glaze[ai],feather),aedge,
                 mix(.92f,glaze[bi],feather),bedge,tones[1],int(185*feather*coverage));
            fill(a.blade,b.blade,aedge-.046f,aedge,bedge-.045f,bedge,tones[2],int(228*feather*coverage));
        }
    }
    void perfectStep(const Motion &m, const Combat &fight) {
        if (!fight.evadeFlash) return;
        const int age=16-fight.evadeFlash;
        const int x=int(m.x)-cx, y=int(m.y)-cy;
        for (int i=0;i<4;++i) {
            int dx=-fight.dodgeFace*(34+i*14+age*2);
            int dy=-95+i*26-age;
            line(x+dx,y+dy,x+dx-fight.dodgeFace*(23-i*4),y+dy+5,
                 i%2?0xaadbd0:0xeadabc,11*fight.evadeFlash,1);
        }
    }
    void debug(const Motion &m, const Combat &fight) {
        if (!fight.lab.boxes)
            return;
        if (!m.arena)
            for (auto &t : fight.targets)
                disc(int(t.x) - cx, int(t.y) - cy, 46, 0xffb867, 256, 2);
        int x = int(m.x) - cx, y = int(m.y) - cy;
        for (int i = -47; i <= 47; i++) {
            pixel(x + i, y, 0x68f7ed);
            pixel(x + i, y - 272, 0x68f7ed);
        }
        for (int i = 0; i <= 272; i++) {
            pixel(x - 47, y - i, 0x68f7ed);
            pixel(x + 47, y - i, 0x68f7ed);
        }
        if (!fight.action.active())
            return;
        auto b = fight.blade;
        int rr = fight.lab.edge;
        for (int j = int(fminf(b.grip.y, b.tip.y)) - rr; j <= fmaxf(b.grip.y, b.tip.y) + rr; ++j)
            for (int i = int(fminf(b.grip.x, b.tip.x)) - rr; i <= fmaxf(b.grip.x, b.tip.x) + rr; ++i) {
                auto p = Combat::nearest(b, i, j);
                float d = hypotf(p.x - i, p.y - j);
                if (d <= rr + 1)
                    pixel(i - cx, j - cy, 0xff4465, d >= rr - 1 ? 256 : 106);
            }
    }
    void text(int x,int y,const char *s,int col,int size=3){
        Interface::Canvas{buf}.text(Interface::Small,x,y+(size==2?17:21),s,col);
    }
    void panel(const Settings &lab, const Vitality &life) {
        if (!lab.open)
            return;
        int x = width - 550, y = 54;
        for (int i = 0; i < 700; i++)
            for (int j = 0; j < 500; j++)
                pixel(x + j, y + i, i < 3 ? 0xecc782 : 0x0d1927, 237);
        text(x + 24, y + 24, "LAB  -  TRAVESSIA", 0xffe1a2);
        const char *names[] = {"HITSTOP MS", "TREMOR PX", "RAIO PX", "VOLUME",   "DASH SOLO", "DASH AR",
                               "DESLIZE",    "IMPULSO",   "RECUO",   "VIDA MAX", "LUME",      "HP DEBUG","TÉCNICAS"};
        int values[] = {int(lab.stop * 1000 / 120.f + .5f),
                        lab.shake,
                        lab.edge,
                        lab.volume,
                        lab.rush,
                        lab.flight,
                        lab.slide,
                        lab.kick,
                        lab.recoil,
                        lab.capacity,
                        life.energy,
                        lab.foeHud,
                        lab.allAbilities};
        int maxs[] = {100, 12, 25, 100, 2400, 2400, 400, 1250, 950, Vitality::slots, life.reserve, 1, 1};
        for (int i = 0; i < Settings::rows; i++) {
            int yy = y + 75 + i * 41, clr = lab.cursor == i ? 0x75ffec : 0xdcdde1;
            text(x + 24, yy, names[i], clr);
            char n[8];
            snprintf(n, sizeof n, "%3d", values[i]);
            text(x + 380, yy, n, clr);
            line(x + 230, yy + 10, x + 350, yy + 10, 0x3b5067, 256, 2);
            diamond(x + 230 + 120 * values[i] / maxs[i], yy + 10, 5, 8, clr);
        }
#ifdef PS4
        text(x + 26, y + 658, "L2 CURA   CIRCULO DANO   L3 REINICIAR", 0x86d6db, 2);
#else
        text(x + 26, y + 658, "Q CURA    H DANO    R REINICIAR", 0x86d6db, 2);
#endif
        text(x + 26, y + 627, "CIMA BAIXO   -   ESQ DIR", 0xeac290, 2);
    }
    // World-anchored strands unwind from each dash sample. Color follows the takeoff surface.
    void spectral(const Motion &m) {
        // One flowing wake between the oldest and newest samples; fade in world space.
        const Motion::Echo *head = nullptr, *tail = nullptr;
        for (const auto &e : m.echoes)
            if (e.life) {
                if (!head || e.life > head->life)
                    head = &e;
                if (!tail || e.life < tail->life)
                    tail = &e;
                int id = int(&e - m.echoes);
                float t = 1 - e.life / 18.f;
                int x = int(e.x - 65 * e.face * t) - cx,
                    y = int(e.y - 58 - (id * 37) % 112 - t * t * 85) - cy;
                diamond(x, y, 2 + id % 3, 5 + id % 5, id % 3 ? 0xfffbdb : 0x9dfaff, int(226 * (1 - t)));
            }
        if (head) {
            float strength = head->life / 18.f;
            int length = project(int(fabsf(head->x - tail->x)) + 55);
            for (int strand = 0; strand < 5; strand++) {
                int col = strand == 3 ? 0xffedaf
                          : head->air ? (strand % 2 ? 0xbcd8ff : 0x7661e8)
                                      : (strand % 2 ? 0xa4ffec : 0x118ca0);
                for (int k = 0; k < length; ++k) {
                    float u = k / float(length);
                    float t = pi * u;
                    int x = project(int(head->x - head->face * 40) - cx) - head->face * k;
                    int y = int(head->y - 75 - 19 * strand + u * (22 - 10 * strand) +
                                (11 + 14 * u) * sinf(t * 1.73f + strand * .78f + m.time * 14) - 36 * u * u) -
                            cy;
                    y = project(y);
                    float radius =
                        zoom * (strand % 2 ? 4 : 13) * (1 - u) * (.8f + .45f * sinf(t * 2 + strand));
                    int alpha = int(207 * strength * (1 - u * u));
                    for (int j = -int(radius); j <= radius; j++)
                        screenPixel(x, y + j, col, int(alpha * (1 - abs(j) / (radius + 1))));
                    if (strand == 2 || strand == 1)
                        screenPixel(x, y - int(radius), 0xeefffe, alpha);
                }
            }
        }
        if (m.wall || m.kickAge) {
            int dir = m.wall ? m.wall : m.lastWall;
            int x = int(m.wall ? m.x + dir * Motion::half : m.kickX) - cx;
            int y = int(m.wall ? m.y : m.kickY) - cy;
            for (int j = 0; j < 12; j++) {
                float t = m.wall ? fmodf(m.time * 3 + j * .31f, 1.f) : 1 - m.kickAge / 32.f;
                int X = x - dir * int(t * (m.wall ? 28 : 110) * (1 + .55f * cosf(j * 5)));
                int Y = y - 25 - int((m.wall ? 120 : -90) * t + 25 * sinf(j * 8));
                line(X, Y, X + dir * (m.wall ? 3 : 14), Y + (m.wall ? 11 : -9), j % 2 ? 0x88fff8 : 0xffdc98,
                     int(215 * (1 - t)), 1);
                diamond(X, Y, 2, 5, 0xfff9cf, int(240 * (1 - t)));
            }
        }
    }
    void recoil(const Motion &m) {
        if (!m.stun)
            return;
        float u = 1 - m.stun / 26.f;
        int x = int(m.hitX) - cx, y = int(m.hitY) - cy - 135;
        for (int j = 0; j < 15; j++) {
            float a = 2 * pi * j / 15 + .18f;
            float r = (1 - (1 - u) * (1 - u)) * (95 + j % 4 * 23);
            int X = x + int(r * cosf(a)), Y = y + int(r * sinf(a));
            line(X, Y, X + int(36 * (1 - u) * cosf(a)), Y + int(36 * (1 - u) * sinf(a)),
                 j % 2 ? 0xff8b79 : 0xffdfb4, int(225 * (1 - u)), 1);
            diamond(X, Y, 3, 7, 0xffeed9, int(225 * (1 - u)));
        }
        if (u < .36f) {
            int f = int(245 * (1 - u / .36f));
            diamond(x, y, 12, 105, 0xffbc85, f);
            diamond(x, y, 93, 9, 0xffffef, f);
        }
    }
    void effects(const Combat &c,bool textured=false) {
        if(!textured)for (auto &p : c.sparks)
            if (p.age) {
                int x = int(p.x) - cx, y = int(p.y) - cy;
                int a = p.age < 12 ? p.age * 20 : 240;
                line(x, y, x - int(p.vx * .033f), y - int(p.vy * .033f), p.vx > 0 ? 0xffcb73 : 0xb7fffc, a,
                     1);
                diamond(x, y, 2, 4, 0xfffce0, a);
            }
        if (c.flash) {
            int x = int(c.point.x) - cx, y = int(c.point.y) - cy, n = c.flash;
            if (c.impactCut!=Cut::None) {
                bool lift = c.impactCut == Cut::Up, crush = c.impactCut == Cut::Down;
                unsigned col = lift ? 0x88fdf7 : crush ? 0xff9255 : 0xffda75;
                float angle = lift ? -1.39f : crush ? 1.24f : -.24f;
                float strength = c.lethal ? 1.45f : 1.f;
                for (int j = -3; j <= 3; j++) {
                    float reach = (4 - abs(j)) * n * 1.48f * strength;
                    int dx = int(reach * cosf(angle) * c.impactDirection), dy = int(reach * sinf(angle));
                    int u = x + int(-j * sinf(angle)), v = y + int(j * cosf(angle) * c.impactDirection);
                    line(u - dx, v - dy, u + dx, v + dy, j ? col : 0xffffeb, n * 19);
                }
                disc(x, y, 10 + int(strength * (13 - n) * 8), col, n * 14, 2);
            }
            for (int k = 0; k < 6; k++) {
                float a = k * pi / 3 + .35f;
                float r = 22 + (12 - n) * 4;
                line(x + int(r * cosf(a)), y + int(r * sinf(a)), x + int((r + 2 * n) * cosf(a)),
                     y + int((r + 2 * n) * sinf(a)), 0xfff3ac, n * 12, 1);
            }
            const unsigned pale[] = {0xffdfaa,0xffc392,0xadf4f1,0xffd197};
            unsigned pigment = pale[c.material];
            diamond(x, y, 4, n * 3, pigment, n * 11);
            diamond(x, y, n * 4, 4, pigment, n * 11);
            diamond(x, y, n / 2, n * 2, 0xffffed, n * 16);
        }
    }
};
