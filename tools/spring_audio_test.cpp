#include "../ldtk.h"
#include "../sound.h"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace Ruins;
using A = SpringAudio;
static Sound s;
static Motion m;
static Combat c;
static Journey j;
static int16_t samples[2 * 800];

static void tick(Input in = {}, Cut cut = Cut::None, bool use = false) {
    j.step(c, m, in, cut, use);
    s.update(m, c, j);
    s.mixFrames(samples, 400);
    c.sounds = 0;
}
static void at(int x, int y, int flags = 0) {
    j.flags = flags;
    j.enter(c, m, Spring, x, y, true);
    j.fade = 0;
    j.leaving = false;
    c.sounds = 0;
    s.update(m, c, j);
}
static int count(A::Clip clip) {
    int n = 0;
    for (auto &v : s.spring.voices)
        n += v.clip == clip && v.cursor < v.end;
    return n;
}
int main() {
    assert(world().load(nullptr) && s.load());
    auto &a = s.spring;
    auto &l = level(Spring);
    assert(!l.find(Moth) && !l.find(Jelly));
    at(288, 1456);
    // Measure completely silent surroundings and the attack onset independently.
    auto defaults = a.levels;
    a.levels.cave = a.levels.music = a.levels.water = 0;
    for (int i = 0; i < 240; i++)
        tick();
    assert(!a.next);
    for (auto cut : {Cut::Across, Cut::Up, Cut::Down}) {
        for (int i = 1; i <= 120; i++) {
            tick({}, i == 1 ? cut : Cut::None);
            if (i < 4)
                assert(!count(A::Slash));
            if (i == 4)
                assert(count(A::Slash) == 1 && c.action.tick == 4);
        }
    }
    puts("Idle: 0 footfalls; attack audio fired at animation tick 4 for all three cuts.");
    auto probe = [&](int x, int y, A::Clip id) {
        at(x, y);
        m.vx = 410;
        m.feet[0].plantedX = x;
        m.feet[0].planted = true;
        s.update(m, c, j);
        assert(count(id) == 1);
        int next = a.next;
        s.update(m, c, j);
        assert(next == a.next);
        m.feet[0].planted = false;
        s.update(m, c, j);
        m.grounded = false;
        m.feet[1].planted = true;
        s.update(m, c, j);
        assert(a.next == next);
        m.grounded = true;
        m.landings++;
        s.update(m, c, j);
        assert(count(A::Land) == 1 && count(id) == 2);
        for (int i = 0; i < 60; i++)
            s.mixFrames(samples, 800);
    };
    probe(624, 1456, A::Limestone);
    probe(1024, 1408, A::Wood);
    probe(1920, 2784, A::Shale);
    puts("Ground contact: limestone, wood, wet shale; no retrigger while planted, no air steps or double "
         "landing.");
    at(624, 1456);
    tick({}, Cut::None, true);
    assert(j.wait && count(A::Rest) == 1);
    for (int i = 0; i < 110; i++)
        tick();
    assert(count(A::Rest) == 1);
    at(1024, 1408);
    tick({}, Cut::None, true);
    assert(!count(A::Ferry) && !j.leaving);
    at(1024, 1408, Ferry);
    tick({}, Cut::None, true);
    assert(count(A::Ferry) && j.leaving);
    at(3344, 1664);
    tick({}, Cut::None, true);
    assert(!count(A::Winch));
    at(3344, 1664, Victory);
    tick({}, Cut::None, true);
    assert(count(A::Winch) && j.leaving);
    at(2576, 480, Victory);
    tick({}, Cut::None, true);
    assert(count(A::Pickup) && m.flags & Plume);
    puts("Rest, ferry lock and departure, lift lock and departure, plume pickup OK.");
    // Inject cue bits without adding creatures to the LDtk.
    c.foe.x = m.x - 330;
    c.foe.y = m.y;
    c.nacar.x = m.x + 330;
    c.nacar.y = m.y;
    c.point = {m.x, m.y};
    c.sounds = Vespera::Call | Nacar::Call | 8;
    s.update(m, c, j);
    c.sounds = 0;
    assert(count(A::Stone) && count(A::Flying) && count(A::Hit));
    for (auto v : a.voices) {
        if (v.clip == A::Stone)
            assert(v.l > v.r);
        if (v.clip == A::Flying)
            assert(v.l < v.r);
    }
    int peak = 0;
    for (int i = 0; i < 240; i++) {
        s.mixFrames(samples, 800);
        for (auto v : samples)
            peak = std::max(peak, abs(int(v)));
    }
    assert(peak > 0 && peak < 32767);
    printf("Synthetic cue test, stone left and flyer right, impact and concurrent tails: peak %d/32768.\n",
           peak);
    a.levels = defaults;
    at(1024, 1248);
    assert(a.targetR > a.targetL);
    at(1824, 1248);
    assert(a.targetL > a.targetR);
    at(1920, 2784);
    assert(a.targetL > .99f && a.targetR > .99f);
    at(100, 1456);
    assert(a.targetL + a.targetR < .1f);
    puts("Water moves right to left across the shell and reaches full level at drain.");
    // Force a clean transition out before following a complete, uncut score cycle.
    m.site = Bell;
    s.update(m, c, j);
    for (int i = 0; i < 150; i++)
        s.mixFrames(samples, 800);
    assert(!a.room && !a.theme && !a.score);
    at(96, 1456);
    int silent = 0, turns[2] = {}, gaps = 0;
    double energy = 0;
    int before = 0;
    for (int i = 0; i < 86 * 60; i++) {
        int startCave = a.cave, startWater = a.water;
        s.mixFrames(samples, 800);
        turns[0] += a.cave < startCave;
        turns[1] += a.water < startWater;
        gaps += a.pause > 0;
        bool zero = true;
        for (auto v : samples) {
            energy += double(v) * v;
            zero &= v == 0;
            before = std::max(before, abs(int(v)));
        }
        silent += zero;
    }
    assert(turns[0] >= 2 && turns[1] >= 4 && gaps > 1000 && silent >= 40 && before < 32767 && energy > 0);
    printf("86 s: %d cave wraps, %d water wraps, %.2f s score break, %.2f s silence away from water, peak "
           "%d/32768.\n",
           turns[0], turns[1], gaps / 60., silent / 60., before);
    for (int id : {int(A::Cave), int(A::Water), int(A::Theme)}) {
        auto &w = a.bank[id];
        int jump = 0;
        for (int ch = 0; ch < 2; ch++) {
            int lap = id == A::Cave ? A::caveLap : id == A::Water ? A::waterLap : 0;
            jump = std::max(jump, abs(int(w.pcm[2 * lap + ch]) - w.pcm[2 * w.frames - 2 + ch]));
        }
        printf("Seam %d: maximum channel difference %d/32768.\n", id, jump);
        assert(jump < 1024);
    }
    c.lab.volume = 0;
    s.update(m, c, j);
    for (int i = 0; i < 20; i++)
        s.mixFrames(samples, 800);
    for (auto v : samples)
        assert(v == 0);
    puts("Master mute and transition OK.");
}
