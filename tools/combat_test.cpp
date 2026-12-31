#define SDL_MAIN_HANDLED
#include "../sound.h"
#include "../controls.h"
#include "../room.h"
#include <cassert>
#include <vector>
#include <algorithm>

static void strike(Cut kind, int face, bool air, bool miss) {
    Motion m;
    m.face = face;
    if (air) {
        m.grounded = false;
        m.y = 500;
        m.grace = 0;
        m.air = m.fall = 1;
        m.vy = 170;
    }
    Combat c;
    auto &target = c.targets[0];
    target.x = m.x + face * (miss ? 350 : kind == Cut::Up ? 45 : air && kind == Cut::Down ? 28 : 165);
    target.y = m.y - (kind == Cut::Up ? (air ? 270 : 310) : air && kind == Cut::Down ? -40 : 127);
    int hits = 0, swishes = 0, stops = 0;
    for (int k = 0; k < 60; k++) {
        bool paused = c.freeze > 0;
        float time = m.time;
        c.step(m, {}, k ? Cut::None : kind);
        if (paused) {
            ++stops;
            assert(m.time == time);
        }
        if (c.sounds & 8) {
            ++hits;
            assert(c.action.active() && c.shakeLife && c.flash);
        }
        if (c.sounds & 7) {
            ++swishes;
            assert(c.action.tick == 4 && (c.sounds & 7) == 1 << (int(kind) - 1));
        }
        c.sounds = 0;
    }
    const Action swing{kind,face,1,air};
    const int hitStop=(c.lab.stop*swing.timing().stopPercent+50)/100;
    assert(swishes == 1 && hits == !miss && target.hits == hits && stops == hits * hitStop);
    assert(c.action.kind == Cut::None && !c.freeze && !c.shakeLife && !c.flash);
}
int main() {
    {
        Motion turn;
        Combat chain;
        chain.action = {Cut::Across, 1, 30, false};
        chain.step(turn, {1, false, false}, Cut::Up);
        for (int n = 0; n < 7; ++n)
            chain.step(turn, {-1, false, false}, Cut::None);
        assert(chain.action.kind == Cut::Up && chain.action.direction == 1);
        puts("Queued attack keeps the direction at button press OK");
    }
    for (auto k : {Cut::Across, Cut::Up, Cut::Down})
        for (int d : {-1, 1})
            for (bool air : {false, true})
                for (bool miss : {false, true})
                    strike(k, d, air, miss);
    puts("24 cases OK: ground/air, left/right, 3 arcs, hit and miss, sound cues, single contact, freeze "
         "length");
    for (int face : {-1, 1}) {
        Motion drop;
        drop.face = face;
        drop.grounded = false;
        drop.y = 500;
        drop.grace = 0;
        drop.air = drop.fall = 1;
        drop.vy = 170;
        Combat reach;
        reach.targets[0] = {drop.x + face * 45, 190};
        for (int k = 0; k < 38; ++k)
            reach.step(drop, {}, k ? Cut::None : Cut::Up);
        assert(!reach.targets[0].hits);
    }
    puts("Ascending blade misses target 310 px above initial foot position during descent, both sides OK");
    Motion m;
    Combat c;
    c.step(m, {}, Cut::Across);
    for (int n = 0; n < 18 && !c.freeze; ++n)
        c.step(m, {}, Cut::None);
    assert(c.freeze == 5);
    c.step(m, {0, false, true}, Cut::None);
    for (int n = 0; n < 5; n++)
        c.step(m, {}, Cut::None);
    assert(m.launches == 1 && !m.grounded);
    while (c.action.tick < 30)
        c.step(m, {}, Cut::None);
    c.step(m, {}, Cut::Down);
    for (int n = 0; n < 7; n++)
        c.step(m, {}, Cut::None);
    assert(c.action.kind == Cut::Down && c.action.aerial);
    Combat free;
    Motion run, reference;
    free.lab.stop = free.lab.shake = 0;
    for (int n = 0; n < 150; ++n) {
        Input input = {1, n >= 50 && n < 90, false};
        free.step(run, input, n % 40 ? Cut::None : Cut::Across);
        reference.step(input);
        assert(!free.freeze && run.x == reference.x && run.y == reference.y && run.cam == reference.cam);
    }
    assert(free.targets[0].hits);
    puts("Queued jump during hitstop, chained attack, motion and camera with hitstop off OK");
    LabButtons pad;
    Settings lab;
    pad.route({}, pad.Panel | pad.Debug, &lab);
    assert(lab.open && lab.boxes);
    pad.route({}, pad.Down | pad.Right | pad.Attack, &lab);
    assert(lab.shake == 6 && pad.request == Cut::Across);
    pad.route({}, pad.Down | pad.Right | pad.Attack, &lab);
    assert(lab.shake == 6 && pad.request == Cut::None);
    pad.route({}, pad.Panel, &lab);
    pad.route({}, pad.Down | pad.Attack, &lab);
    assert(!lab.open && pad.request == Cut::Down);
    for (int i = 0; i < 4; ++i) {
        lab.cursor = i;
        for (int j = 0; j < 112; ++j)
            lab.change(-1);
    }
    assert(!(lab.stop || lab.shake || lab.edge || lab.volume));
    for (int i = 0; i < 4; ++i) {
        lab.cursor = i;
        for (int j = 0; j < 112; ++j)
            lab.change(1);
    }
    assert(lab.stop == 12 && lab.shake == 12 && lab.edge == 25 && lab.volume == 100);
    puts("Lab toggles, parameter limits and attack edge detection OK");
    Sound sound;
    assert(sound.load());
    // The slowest cue plays a 360 ms source in about 1230 ms.
    std::vector<int16_t> samples(2 * 64000);
    for (unsigned mask = 1; mask <= (1u << 30); mask *= 2) {
        sound.trigger(mask, 75);
        sound.mixFrames(samples.data(), 64000);
        assert(*std::max_element(samples.begin(), samples.end()) > 500);
        sound.trigger(mask, 0);
        sound.mixFrames(samples.data(), 64000);
        for (auto v : samples)
            assert(!v);
    }
    puts("31 audio events at 48 kHz, playback and mute OK");
}
