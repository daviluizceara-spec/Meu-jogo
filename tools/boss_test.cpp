#include "../room.h"
#include "boss_route.h"
#include <cassert>
#include <initializer_list>

using G = Guardian;
static unsigned base[width * height], screen[width * height];

static void patterns() {
    for (int phase = 0; phase < 2; phase++)
        for (int direction : {-1, 1})
            for (int move = 0; move < 4; move++) {
                Combat c;
                Motion m;
                c.startBoss(m);
                G &b = c.boss;
                b.x = 1380;
                b.second = phase;
                b.count = phase ? 3 - move : move;
                m.x = b.x + direction * (move == G::Rush ? 956 : 412);
                b.plan(m);
                assert(b.face == direction && b.move == move);
                float lock = b.lock;
                for (int i = 0; i < b.windup; i++) {
                    assert(b.state == G::Tell);
                    b.hazards([](Blade, float) { assert(false); });
                    b.step(m);
                }
                assert(b.state == G::Strike && b.age == 0);
                // A target on the mark takes a single hit, even if its immunity expires inside the hazard.
                int damage = 0;
                while (b.state == G::Strike) {
                    int hp = c.life.hp;
                    m.x = lock;
                    m.y = 900;
                    m.immunity = 0;
                    c.battle(m, {});
                    damage += hp - c.life.hp;
                    if (move == G::Spires) {
                        Motion safe;
                        safe.x = lock + direction * 252;
                        b.hazards([&](Blade h, float radius) { assert(!touches(h, safe, radius)); });
                    }
                }
                assert(damage == 1 && b.spent && b.state == G::Rest);
                for (int i = 0; i < b.recovery; i++) {
                    b.hazards([](Blade, float) { assert(false); });
                    b.step(m);
                }
                assert(b.state == G::Stalk);
            }
    puts("Guardian: 16 patterns (4 attacks x 2 directions x 2 phases), safe tells, one contact per attack, "
         "spire gaps and recovery OK");
}

static void interface(Room &room) {
    Motion m;
    Combat c;
    for (int pair = 0; pair < 2; pair++) {
        c.restart(m, true, pair);
        c.lab.foeHud = 0;
        room.draw(base, m, &c);
        c.lab.foeHud = 1;
        room.draw(screen, m, &c);
        assert(!memcmp(base, screen, sizeof base));
        c.foe.hp = 1;
        c.nacar.hp = 1;
        room.draw(screen, m, &c);
        assert(!memcmp(base, screen, sizeof base));
        c.lab.open = true;
        room.draw(screen, m, &c);
        c.foe.hp = 3;
        c.nacar.hp = 2;
        room.draw(base, m, &c);
        assert(memcmp(base, screen, sizeof base));
        c.lab.open = false;
    }
    puts("Common enemy HUD: pixel-identical gameplay at different HP and debug settings, values available "
         "inside lab only OK");
}

int main() {
    patterns();
    Room room;
    assert(room.init("assets/motion.bin"));
    interface(room);
    Motion m;
    Combat c;
    c.startBoss(m);
    auto &b = c.boss;
    int sequence[2] = {}, hits = 0, fractures = 0, states = 0, events = 0;
    bool lag = false;
    UiAnim::Meter health;health.reset(b.hp);
    for (int k = 0; k < 5000; k++) {
        Cut cut = Cut::None;
        auto cmd = bossRoute(c, m, cut);
        for (int j = 0; j < 2; ++j) {
            auto state = b.state;
            int hp = b.hp;
            c.step(m, cmd, j ? Cut::None : cut);
            cmd.dash = cmd.tap = false;
            if (state == G::Arrival || state == G::Fracture || state == G::Fall)
                assert(hp == b.hp);
            if (b.hp != hp) {
                assert(hp == b.hp + 1);
                ++hits;
            }
            health.update(b.hp,UiAnim::fromTicks(1),false,true);
            assert(health.loss.get()>=health.shown.get()-.001f&&health.shown.get()>=b.hp);
            if (health.shown.get()+0.5f<health.loss.get())
                lag = true;
            if (b.state != state && b.state == G::Fracture) {
                assert(b.hp == 8);
                ++fractures;
            }
            bool sample = !(states & (1 << b.state));
            states |= 1 << b.state;
            if (b.state == G::Strike && b.age == 25) {
                sequence[b.second] |= 1 << b.move;
                sample = true;
            }
            if (sample || (b.state == G::Fall && b.age == 200) || (b.state == G::Fracture && b.age == 95)) {
                c.lab.boxes = true;
                room.draw(screen, m, &c);
                c.lab.boxes = false;
            }
            events |= c.sounds;
            c.sounds = 0;
        }
        if (b.state == G::Gone)
            break;
    }
    assert((events >> 26) == 31 && lag && states == 255 && fractures == 1);
    assert(sequence[0] == 15 && sequence[1] == 15 && hits == G::maximum && c.life.alive() &&
           b.state == G::Gone);
    c.resetRoom(m);
    assert(m.sanctum && b.state == G::Arrival && !b.second && b.hp == G::maximum &&
           c.life.hp == c.life.maximum);
    // Standing still must also allow a loss and a clean retry.
    for (int j = 0; j < 5000 && c.life.alive(); j++)
        c.step(m, {}, Cut::None);
    assert(!c.life.alive());
    c.resetRoom(m);
    assert(c.life.alive() && m.sanctum && !m.stun && b.age == 0 && !b.spent && !c.freeze);
    c.switchRoom(m);
    assert(m.arena && !m.sanctum && c.pair);
    c.switchRoom(m);
    assert(m.arena && !m.sanctum && !c.pair);
    c.switchRoom(m);
    assert(!m.arena && !m.sanctum);
    c.switchRoom(m);
    assert(m.sanctum && b.state == G::Arrival);
    puts("Guardian: input replay, all 8 states, 4 moves per phase, 16 hits, delayed health, 5 distinct cue "
         "IDs, win/loss retries and 4 rooms OK");
}
