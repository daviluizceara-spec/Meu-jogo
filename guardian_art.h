#pragma once
#include "ink.h"
#include "ui_animation.h"
struct GuardianArt {
    Piece p[12];
    unsigned *scene = nullptr;
    ~GuardianArt() {
        free(scene);

    }
    bool load() {
#ifdef PS4
        SpringStream data("/app0/assets/guardian.zbin");
#else
        Data data("assets/guardian.bin");
#endif
        for (auto &part : p)
            if (!part.read(data))
                return false;
#ifdef PS4
        // Region battles use the Shrine panorama, never the lab backdrop.
        return true;
#else
        scene = (unsigned *)malloc(width * height * 4);
        return scene && data.read(scene,width*height*4);
#endif
    }
    size_t residentBytes() const {
        size_t total=scene?size_t(width)*height*4:0;
        for (const auto &part : p) if (part.pixels) total+=size_t(part.w)*part.h*4;
        return total;
    }
    void background(Ink &i, const Guardian &b) {
        if(!scene){memset(i.buf,0,width*height*4);return;}
        memcpy(i.buf, scene, width * height * 4);
        for (int j = 0; j < 92; j++) {
            int x = (j * 193 + 72) % width + int(sinf(j + b.clock) * 13);
            int y = 803 - int(fmodf(j * 271.f + b.clock * (17 + j % 31), 808));
            i.diamond(x, y, 1 + j % 3, 2 + j % 6, b.opening() > .5f ? 0xff7a36 : 0xffe3ae,
                      int(96 + 91 * cosf(b.clock * 2 + j)));
        }
        for (int x = 136; x < width; x += 416) {
            for (int j = 5; j > 0; j--)
                i.disc(x, 487, j * 11, 0xff8843, 7 + int(3 * sinf(b.clock * 9 + x)));
        }
    }
    void draw(Ink &i, const Guardian &b, bool debug) {
        if (b.state == Guardian::Gone)
            return;
        float clock = b.clock, t = b.tilt(), fold = b.fold(), flare = b.opening(), f = b.force(),
              wind = b.charge();
        float fade = b.state == Guardian::Fall ? Motion::ease((b.age - 130) / 154.f) : 0;
        int dir = b.face, x = int(b.x) - i.cx, y = int(b.y) - i.cy;
        unsigned gold = flare > .5f ? 0xff7234 : 0x71f9e0;
        auto put = [&](int id, Point2 a, int px, int py, float angle, float scale, int shade = 256,
                       float span = 1.f) {
            auto &q = p[id];
            q.zoom = i.zoom * scale;
            q.span = span;
            q.light = id != 11 ? int(136 * Motion::ease((b.recoil - 8) / 14.f)) : 0;
            q.dissolve = fade;
            Joint joint(angle, {float(px), float(py)}, {dir * (a.x - i.cx) / scale, (a.y - i.cy) / scale});
            // Atlas edges were already filtered at 2x during baking.
            q.paint<false>(i.buf, joint, dir, 0, 320, shade);
        };
        auto pos = [&](float u, float v) { return b.local(u, v); };
        auto glow = [&](Point2 a, int r, float strength) {
            int X = int(a.x) - i.cx, Y = int(a.y) - i.cy;
            for (int j = 5; j > 0; --j)
                i.disc(X, Y, j * r / 5, gold, int(33 * strength * (1 - fade)));
            i.diamond(X, Y, r / 7, r / 3, 0xfffac6, int(226 * strength * (1 - fade)));
        };
        for (int j = 0; j < 12; j++)
            i.line(x - 300 + 16 * j, 900 - i.cy - j, x + 300 - 16 * j, 900 - i.cy - j, 0x090a1a,
                   int(120 * (1 - fade)));
        auto head = pos(18, -282);
        auto ring = pos(-18, -275);
        if (flare < .86f) {
            p[10].opacity = int(256 * (1 - flare) * b.reveal());
            put(10, ring, 160, 160, clock * .11f, 1.72f + .3f * flare);
        }
        if (flare > 0) {
            for (int j = 0; j < 17; j++) {
                float a = j * 2 * pi / 17 + clock * .38f;
                float r = (213 + 34 * sinf(clock * 2 + j * 5)) * flare + fade * 194;
                int X = int(ring.x + cosf(a) * r) - i.cx, Y = int(ring.y + sinf(a) * r) - i.cy;
                int A = int(244 * flare * (1 - fade));
                i.disc(X, Y, 19, 0xff5922, A / 8);
                i.diamond(X, Y, 6, 18 + j % 4 * 5, 0xff7836, A);
                i.diamond(X, Y + 6, 3, 11, 0xfff4b2, A);
            }
        }
        float cloth = .09f * sinf(clock * 3) + .12f * b.pace + .46f * f -
                      .21f * b.settle() + .26f * b.stagger();
        put(8, pos(-64, -170), 244, 44, cloth + .16f, 1.61f, 210);
        put(9, pos(-115, -141), 269, 42, cloth + .38f + .09f * sinf(clock * 5), 1.4f);
        auto link = [&](int id, Point2 a, Point2 z, float size, int shade) {
            float dx = (z.x - a.x) * dir, dy = z.y - a.y;
            put(id, a, 48, 160, atan2f(dy, dx), size, shade, (hypotf(dx, dy) + 26) / (216 * size));
        };
        for (int side = -1; side <= 1; side += 2) {
            float step = side * b.pace * 65 * sinf(b.stride);
            float lift = b.pace * 41 * fmaxf(0, side * cosf(b.stride));
            if (b.state == Guardian::Strike && b.move == Guardian::Vault)
                lift += (side < 0 ? 90 : 45) * sinf(pi * limit(b.age / 70.f, 0, 1));
            Point2 foot{b.x + dir * (side * (117 + 49 * f + 21 * fold) + step), b.y - lift};
            float shin = side > 0 ? .11f + .28f * fold : -.21f - .66f * fold - .48f * f;
            float len = 154 - 67 * fold - 31 * f;
            Point2 knee{foot.x + dir * len * sinf(shin), foot.y - len * cosf(shin)};
            int shade = side < 0 ? 155 : 256;
            link(4, pos(60 * side, 0), knee, .87f, shade);
            put(3, foot, 150, 278, shin, .68f, shade);
        }
        auto arm = b.weapon();
        auto shoulder = pos(127, -156);
        Point2 elbow{mix(shoulder.x, arm.hand.x, .45f) - dir * (44 + 77 * f),
                     mix(shoulder.y, arm.hand.y, .48f) + 99};
        link(4, shoulder, elbow, .95f, 193);
        link(5, elbow, arm.hand, .81f, 226);
        put(9, pos(13, -26), 237, 38, -.52f + .10f * sinf(clock * 4) + .38f * f, .78f);
        put(1, pos(0, -100), 160, 158, t, 1.17f);
        put(2, shoulder, 146, 154, t - .25f - .43f * wind, .81f, 210);
        put(0, head, 167, 182, t - .14f + .37f * fold - .28f * b.stagger() + .052f * cosf(clock * 2), 1.05f);
        auto near = pos(-123, -144);
        Point2 fist = pos(-144 + 96 * f, 52 - 62 * wind + 21 * sinf(clock * 3));
        link(5, near, fist, .80f, 232);
        put(6, fist, 155, 144, t + .25f, .61f, 211);
        put(2, near, 149, 168, t + .05f * sinf(clock * 2) - .18f * f, 1.04f);
        put(7, arm.hand, 72, 160, arm.angle, 1.70f);
        put(6, arm.hand, 156, 151, arm.angle - .24f, .52f);
        glow(pos(18, -138), 108, (.46f + .25f * sinf(clock * 4) + wind * .31f + .4f * flare) * b.reveal());
        glow({head.x + dir * 14, head.y + 10}, 72, b.reveal() * (.37f + .47f * flare));
        if (b.move == Guardian::Vault &&
            (b.state == Guardian::Tell || (b.state == Guardian::Strike && b.age < 70))) {
            int mark = int(b.dest) - i.cx;
            for (int k = -1; k <= 1; k += 2)
                i.diamond(mark + 160 * k, 849 - i.cy, 10, 44, 0xff9c54, 221);
            i.line(mark - 160, 888 - i.cy, mark + 160, 888 - i.cy, 0xffbc6a, 195, 3);
        }
        if (b.state == Guardian::Tell || (b.state == Guardian::Strike && b.age < b.timing().first)) {
            float pulse = .5f + .5f * sinf(b.age * .27f);
            glow(b.edge(307), 86, .45f + wind * .62f);
            if (b.move == Guardian::Rush || b.move == Guardian::Reap) {
                int end = int((b.move == Guardian::Rush ? b.dest + dir * (314 + 397) : b.from + dir * (125 + 248 + 393))) - i.cx;
                for (int j = 1; j <= 19; j++)
                    i.diamond(x + (end - x) * j / 20, 882 - i.cy, 9, 3, 0xffbb67, int(198 * wind));
                i.diamond(end, 873 - i.cy, 6, 24, 0xffebac, int(236 * wind));
            }
            if (b.move == Guardian::Spires)
                for (int j = -2; j <= 2; j++) {
                    int mark = int(b.spireX(j)) - i.cx;
                    i.diamond(mark, 892 - i.cy, 88, 13, 0xff8d4b, 224);
                    i.diamond(mark, 847 - i.cy, 9, int(34 + 30 * pulse), 0xfff2ad, 229);
                    for (int s = -1; s <= 1; s += 2)
                        i.line(mark + 46 * s, 892 - i.cy, mark + 46 * s, 388 - i.cy, gold,
                               69 + int(72 * pulse), 1);
                }
        }
        if (b.state == Guardian::Strike) {
            if (b.move == Guardian::Spires)
                for (int j = -2; j <= 2; j++) {
                    float h = b.spikeHeight(j);
                    if (h > 2)
                        put(11, {b.spireX(j), 908}, 160, 304, 0, h / 296, 256, .94f);
                }
            if (b.move == Guardian::Vault && b.age >= 70)
                for (int s = -1; s <= 1; s += 2) {
                    int X = x + int(s * b.wave());
                    i.diamond(X, 848 - i.cy, 52, 96, gold, 219);
                    for (int k = 0; k < 11; k++)
                        i.diamond(X - s * k * 19, 876 - i.cy, 11, 54 - k * 4, 0xffe6a5, 215 - 16 * k);
                }
            if ((b.move == Guardian::Rush || b.move == Guardian::Reap) && b.activeAt(b.age)) {
                auto a = b.edge(318), z = b.edge(400);
                glow(a, 102, .9f * f);
                for (int j = -17; j <= 17; ++j) {
                    int A = int(215 * (1 - abs(j) / 18.f) * f);
                    i.line(z.x - i.cx, z.y - i.cy + j, a.x - i.cx - dir * 290, a.y - i.cy + j * 2 - 79, gold,
                           A);
                }
            }
        }
        if (b.state == Guardian::Fall || b.state == Guardian::Fracture) {
            float q = b.state == Guardian::Fall ? Motion::ease((b.age - 96) / 202.f)
                                                : Motion::ease((b.age - 48) / 158.f);
            for (int j = 0; j < 97; j++) {
                float a = 2.4f * j + q * .42f;
                int X = x + int((70 + q * (239 + j % 6 * 47)) * cosf(a)),
                    Y = y - 262 + int(sinf(a) * 233 - q * (145 + j % 7 * 65));
                i.diamond(X, Y, 3 + j % 6, 7 + j % 17, j % 3 ? 0xff8b49 : 0xffefbf, int(246 * sinf(pi * q)));
            }
            i.disc(x, y - 252, int(520 * q), 0xffd787, int(191 * sinf(pi * q)), 4);
        }
        if (debug) {
            for (int j = 0; j < 3; j++) {
                auto d = b.body(j);
                i.disc(d.center.x - i.cx, d.center.y - i.cy, d.radius, 0xa1ffef, 231, 2);
            }
            b.hazards([&](Blade hit, float r) {
                i.line(hit.grip.x - i.cx, hit.grip.y - i.cy, hit.tip.x - i.cx, hit.tip.y - i.cy, 0xff2944,
                       120, r);
            });
        }
    }
    UiAnim::Meter health;
    UiAnim::Track<3> color;
    bool lastPhase=false,meterReady=false,reduce=false;
    void updateUi(const Guardian &b,double ms,bool restart,bool lessMotion){
        reduce=lessMotion;
        const unsigned phase=b.second?0xbd3959:0xa92e4d;
        if(restart||!meterReady){
            health.reset(b.hp);
            color.set(UiAnim::rgb(phase));
            lastPhase=b.second;
            meterReady=true;
        }
        health.update(b.hp,ms,reduce,true);
        if(reduce)color.set(UiAnim::rgb(phase));
        else{
            color.advance(ms);
            if(lastPhase!=b.second)color.to(UiAnim::rgb(phase),460,UiAnim::Ease::InOut);
        }
        lastPhase=b.second;
    }
    void overlay(Ink &i, const Guardian &b) {
        using namespace Interface;
        Canvas ui{i.buf};
        using namespace UiAnim;
        float enter=b.state==Guardian::Arrival?reveal(b.age-282,88):1;
        float leave=b.state==Guardian::Fall?reveal(b.age-101,112,Ease::InOut):b.state==Guardian::Gone?1:0;
        if(reduce){
            enter=b.state!=Guardian::Arrival||b.age>=282;
            leave=b.state==Guardian::Gone||(b.state==Guardian::Fall&&b.age>=213);
        }
        float visibility=enter*(1-leave);
        if(visibility>0){
            int a=int(visibility*255);
            if(!reduce)ui.dy=int(16*(1-visibility));
            float fill=!reduce&&b.state==Guardian::Arrival?reveal(b.age-291,79,Ease::InOut):1;
            float hp=meterReady&&health.target==b.hp?health.shown.get():float(b.hp);
            float trail=meterReady&&health.target==b.hp?health.loss.get():hp;
            auto &box=UiV3::bossFill;
            int lost=int(box[2]*limit(trail*fill/Guardian::maximum,0,1));
            int actual=int(box[2]*limit(hp*fill/Guardian::maximum,0,1));
            ui.rect(box[0],box[1],box[2],box[3],night,a);
            ui.rect(box[0],box[1],lost,box[3],0xcbb2a0,a);
            ui.rect(box[0],box[1],actual,box[3],meterReady?rgb(color.value):garnet,a);
            ui.inBox(BossRail,UiV3::rail,a);
            const auto terminal=[&](const int *box,bool right){
                int slide=reduce?0:int(24*(1-enter))*(right?1:-1);
                ui.stamp(Terminal,box[0]+box[2]/2+slide,box[1]+box[3]/2,a,right);
            };
            terminal(UiV3::bossLeft,false);
            terminal(UiV3::bossRight,true);
            ui.stamp(Filigree,960,1000,a);
            const int name=b.state==Guardian::Arrival&&!reduce?
                int(a*reveal(b.age-298,52,Ease::InOut)):a;
            ui.center(Menu,930,"GUARDIÃO ANCESTRAL",ivory,name);
            ui.dy=0;
        }
        if(b.state==Guardian::Fall && b.age>170){
            int a=reduce?255:int(255*reveal(b.age-170,55));
            ui.rect(0,0,width,height,night,a*103/255);
            ui.stamp(Crest,960,233,a);
            ui.center(Heading,UiV3::victory[1]+45,"Guardião vencido",bright,a);
            ui.stamp(Filigree,960,454,a);
        }
        if (b.state == Guardian::Arrival) {
            int band = reduce?0:int(86*(1-enter));
            for (int j = 0; j < band; ++j) {
                i.line(0, j, 1919, j, 0x080710);
                i.line(0, height - 1 - j, 1919, height - 1 - j, 0x080710);
            }
            float title=reduce?(b.age>64&&b.age<309?1.f:0.f):reveal(b.age-64,66)*(1-reveal(b.age-245,64,Ease::InOut));
            if (title > 0) {
                int Y = 193 - (reduce?0:int(title*14));
                for (int r = -74; r <= 74; r++)
                    i.line(320, Y + r, 1600, Y + r, 0x0d0b1c,
                           int(202 * title * (1 - Motion::ease((abs(r) - 31) / 43.f))));
                ui.center(Heading,Y+16,"Guardião Ancestral",bright,int(title*255));
                ui.center(Small,Y+80,"Sentinela do Santuário",ivory,int(255*title));
                ui.icon(Filigree,884,Y+33,false,false,int(255*title));
                int length = int(473 * title);
                i.line(960 - length, Y + 48, 960 + length, Y + 48, 0xf6c687, int(238 * title));
                i.diamond(960, Y + 48, 8, 15, 0xffecba, int(255 * title));
            }
        }
    }
};
