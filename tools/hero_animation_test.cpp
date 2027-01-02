#ifdef NDEBUG
#error This test requires assertions.
#endif
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "advanced_route.h"
#include <cassert>
#include <string>
#include <cstdio>

using namespace HeroAnimation;
static Room scene;
static unsigned frame[width * height], legacy[width * height], small[width * height / 4];
static unsigned visits[StateCount]{};
static unsigned events[EventCount]{};
static int rendered = 0, attackFrames = 0, clothFrames = 0, contacts = 0;

static void output() {
    for (int y = 0; y < height; y += 2)
        for (int x = 0; x < width; x += 2)
            small[y * width / 4 + x / 2] = frame[y * width + x];
    assert(fwrite(small, sizeof small, 1, stdout) == 1);
}
static void compare(const Motion &a, const Motion &b, const Combat &c, const Combat &d) {
    assert(a.x == b.x && a.y == b.y && a.vx == b.vx && a.vy == b.vy && a.time == b.time);
    assert(a.cam == b.cam && a.camY == b.camY && a.landings == b.landings && a.launches == b.launches);
    assert(a.seed == b.seed && a.emitted == b.emitted && a.face == b.face && a.grounded == b.grounded);
    assert(a.burst == b.burst && a.wall == b.wall && a.kickAge == b.kickAge && a.stun == b.stun);
    assert(c.life.hp == d.life.hp && c.life.energy == d.life.energy && c.life.channel == d.life.channel);
    assert(c.action.kind == d.action.kind && c.action.tick == d.action.tick && c.freeze == d.freeze);
    assert(c.blade.grip.x == d.blade.grip.x && c.blade.grip.y == d.blade.grip.y &&
           c.blade.tip.x == d.blade.tip.x && c.blade.tip.y == d.blade.tip.y);
    for (int i = 0; i < 4; ++i) assert(c.targets[i].hits == d.targets[i].hits);
}
static void inspect(const Motion &m, const Combat &c, const Player &p) {
    ++visits[p.state];
    for (float v : p.pose.p) assert(std::isfinite(v));
    for (const auto &foot : m.feet)
        if (foot.planted) {
            assert(fabsf(m.x + m.face * foot.offset - foot.plantedX) < .001f);
            assert(foot.lift == 0 && foot.pitch == 0);
            ++contacts;
        }
    if (c.action.kind != Cut::None) {
        auto cut = c.action;
        Motion shot = m;
        shot.face = cut.direction;
        std::fill_n(frame, width * height, 0xff152136);
        std::fill_n(legacy, width * height, 0xff152136);
        scene.actor.draw(frame, shot, cut, Room::zoom, .85f, 0xaabbcc, &p);
        scene.actor.draw(legacy, shot, cut, Room::zoom, .85f, 0xaabbcc);
        if(!std::equal(frame,frame+width*height,legacy))++clothFrames;
        ++attackFrames;
    }
}

int main(int argc, char **argv) {
    const bool capture = argc == 3 && std::string(argv[1]) == "capture";
    const char *saveDir = capture ? argv[2] : argc == 2 ? argv[1] : nullptr;
    assert(!SDL_Init(0) && Ruins::world().load(nullptr) && scene.init("assets/motion.bin"));

    // Same inputs through production world update with and without the animation observer.
    {
        Motion m, baseline;
        Journey j, reference;
        Combat c, old;
        for (int t = 0; t < 794 * 2; ++t) {
            Cut cut;
            Input in = advancedRoute(t / 2,c.lab,cut);
            old.lab = c.lab;
            if (t % 2) {
                in.dash = in.hurt = false;
                cut = Cut::None;
            }
            int age = j.heroAnimation.age;
            auto state = j.heroAnimation.state;
            float time = m.time;
            j.step(c,m,in,cut,false);
            reference.stepWorld(old,baseline,in,cut,false);
            compare(m,baseline,c,old);
            if (m.time == time && t > 0) assert(state == j.heroAnimation.state && age == j.heroAnimation.age);
            inspect(m,c,j.heroAnimation);
            if (capture && !(t % 2) && t < 1230) {
                scene.explore(frame,m,c,j);
                output();
                ++rendered;
            }
        }
        for (int i = 0; i < EventCount; ++i) events[i] += j.heroAnimation.serial[i];
    }
    using namespace Ruins;
    {
        Journey j;
        Motion m;
        Combat c;
        const auto &spring = level(Spring);
        const auto *seat = spring.find(Seat), *start = spring.find(Start);
        assert(seat && start);
        if (saveDir) assert(j.journal.open(saveDir));
        j.enter(c,m,Spring,start->x,start->y,true);
        c.life.hp--;
        // Idle, analog walk, heal and recovering from a lethal blow.
        for (int t = 0; t < 570; ++t) {
            Input in{};
            if (t >= 52 && t < 149) in.axis = .52f;
            if (t >= 196 && t < 312) in.heal = true;
            if (t == 415) c.life.hp = 1;
            if (t == 421) in.hurt = true;
            j.step(c,m,in,Cut::None,false);
            inspect(m,c,j.heroAnimation);
            if (t == 311) assert(c.life.hp == c.life.maximum && j.heroAnimation.serial[Mend] == 1);
            if (capture && !(t % 2)) {
                scene.explore(frame,m,c,j);
                output();
                ++rendered;
            }
        }
        for (int i = 0; i < EventCount; ++i) events[i] += j.heroAnimation.serial[i];
        j.enter(c,m,Spring,seat->x,seat->y,true);
        for (int t = 0; t < 106; ++t) {
            j.step(c,m,{},Cut::None,t == 25);
            inspect(m,c,j.heroAnimation);
            if (capture && !(t % 2)) {
                scene.explore(frame,m,c,j);
                output();
                ++rendered;
            }
        }
        assert(j.heroAnimation.serial[Touch] == 1 && j.checkpoint == Spring);
        if (saveDir) {
            Journal restored;
            assert(!j.failed && restored.open(saveDir));
            assert(restored.current.revision == j.journal.current.revision && restored.current.rest == Spring);
        }
        events[Touch] += j.heroAnimation.serial[Touch];
    }
    // Two jump inputs remain instant, including a ground contact immediately followed by a buffered jump.
    {
        Journey j;
        Motion m;
        Combat c;
        for (int i = 0; i < 240; ++i) {
            Input in{0.f,i == 0 || i == 42,i == 0 || i == 42};
            j.step(c,m,in,Cut::None,false);
            inspect(m,c,j.heroAnimation);
        }
        assert(m.launches == 2 && j.heroAnimation.serial[HeroAnimation::Launch] == 2);
    }
    // Charge and dodge use the authored rig in the same simulation as the campaign.
    {
        Motion m;
        Combat c;
        Player p;
        for (int i = 0; i < 150; ++i) {
            Input in{};
            in.attackHeld = i < 70;
            in.evade = i == 124;
            c.step(m,in,i==0 ? Cut::Across : Cut::None);
            p.advance(m,c,in,false);
            inspect(m,c,p);
            if (i == 55) assert(p.state == Charge);
            if (i == 130) assert(p.state == Dodge);
        }
    }
    const char *names[] = {"idle","walk","run","stop","takeoff","rise","apex","fall","brace","land",
                           "ground dash","air dash","wall slide","wall jump","heal","hurt","death","interact","attack","heal release","dodge","charge"};
    for (int i = 0; i < StateCount; ++i) {
        fprintf(stderr, "%s %u ticks\n", names[i], visits[i]);
        assert(visits[i]);
    }
    for (unsigned n : events) assert(n);
    assert(clothFrames>0);
    fprintf(stderr,"Attack physics equivalent, visual follow-through on %d/%d ticks, grounded supports %d, capture %d frames\n",
            clothFrames,attackFrames,contacts,rendered);
    fprintf(stderr,"Actor atlas %d x %d, controller %zu bytes\n", Actor::atlasWidth, scene.actor.atlasHeight, sizeof(Player));
    scene.stream.join();
    SDL_Quit();
}
