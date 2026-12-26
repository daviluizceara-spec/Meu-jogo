#include <SDL2/SDL.h>
#include <initializer_list>
#include "../room.h"
#include "../controls.h"
#include "ruins_route.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace Ruins;
static unsigned pixels[width * height];
static const char *folder = "build/test-save";
void clearRecords() {
    std::remove("build/test-save/ruinas-0.sav");
    std::remove("build/test-save/ruinas-1.sav");
}
static void settle(Journey &j, Combat &c, Motion &m) {
    for (int k = 0; k < 80 && j.fade; k++)
        j.step(c, m, {}, Cut::None, false);
    assert(!j.fade);
}
static void saveTest() {
    clearRecords();
    Journal saved;
    assert(saved.open(folder));
    assert(saved.commit(Bell, Discovered | Passage));
    assert(saved.commit(Vigil, Gate | Chorus));
    Journal good;
    good.open(folder);
    assert(good.current.rest == Vigil);
    auto file = fopen("build/test-save/ruinas-0.sav", "wb");
    assert(file);
    assert(fwrite(&good.current, 1, 11, file) == 11);
    fclose(file);
    Journal fallback;
    fallback.open(folder);
    assert(fallback.current.rest == Bell && fallback.current.flags == (Discovered | Passage));
    assert(!fallback.commit(Archive, 0) && !fallback.commit(Spring, 127));
    Motion m;
    Combat c;
    Journey j;
    j.begin(c, m, nullptr);
    settle(j, c, m);
    j.step(c, m, {}, Cut::None, true);
    assert(j.failed && j.notice);
    puts("Save: latest record, truncated write fallback, invalid location, unknown flags and unavailable "
         "storage OK");
}
static void connectionTest() {
    Motion m;
    Combat c;
    Journey j;
    int n = 0;
    for (auto d : doors) {
        if (d.target < 0)
            continue;
        j = Journey{};
        j.flags = Gate | Passage | Chorus | Discovered;
        j.enter(c, m, d.site, d.kind == Exit ? (d.x ? room - 52 : 52) : d.x, d.y, true);
        c.life.hp = 3;
        c.life.energy = 5;
        j.step(c, m, {d.x == 0 ? -1.f : 1.f, false, false}, Cut::None, d.kind != Exit);
        assert(j.leaving);
        settle(j, c, m);
        assert(m.site == d.target && m.grounded && m.x == d.spawn && m.y == d.height);
        assert(c.life.hp == 3 && c.life.energy == 5);
        j.step(c, m, {}, Cut::None, false);
        assert(m.grounded && !j.fade);
        ++n;
    }
    j.flags = 0;
    j.enter(c, m, Bell, 3790, 900, true);
    j.step(c, m, {}, Cut::None, true);
    assert(!j.leaving);
    j.enter(c, m, Steps, 3740, 900, true);
    j.step(c, m, {}, Cut::None, true);
    assert(!j.leaving);
    j.enter(c, m, Choir, 4588, 900, true);
    j.step(c, m, {1, false, false}, Cut::None, false);
    assert(!j.leaving);
    j.enter(c, m, Canal, 2280, 310, true);
    c.life.energy = 1;
    j.step(c, m, {}, Cut::None, true);
    assert(c.life.energy == 6);
    for (int x : {1775, 2590}) {
        j.enter(c, m, Steps, x, 900, true);
        for (int k = 0; k < 160 && !j.fade; k++)
            j.step(c, m, {}, Cut::None, false);
        assert(j.fade && c.life.hp == 4);
        settle(j, c, m);
        assert(m.grounded && m.site == Steps && m.y == 900 && (m.x == 860 || m.x == 3550));
    }
    j.checkpoint = Bell;
    j.enter(c, m, Bridge, 1420, 900, true);
    c.life.hp = 1;
    c.receive();
    for (int k = 0; k < 300; k++)
        j.step(c, m, {}, Cut::None, false);
    assert(m.site == Bell && c.life.hp == 5);
    j.training(c, m);
    assert(m.site < 0 && m.sanctum);
    j.training(c, m);
    assert(c.pair);
    j.training(c, m);
    assert(!c.pair);
    j.training(c, m);
    assert(!m.arena);
    j.training(c, m);
    assert(m.site == Bell);
    LabButtons b;
    b.route({}, b.Up | b.Attack, &c.lab);
    assert(!b.use && b.request == Cut::Up);
    b.route({}, b.Use, &c.lab);
    assert(b.use);
    b.route({}, b.Use, &c.lab);
    assert(!b.use);
    printf("%d directed passages including elevated spawns, HP/Lume transfer, locks, font, both falls, "
           "death, training and controls OK\n",
           n);
}
static void fullRun() {
    clearRecords();
    Journey j;
    Motion m;
    Combat c;
    Expedition path;
    j.begin(c, m, folder);
    int entries = 0;
    for (int k = 0; k < 9000; k++) {
        bool use = false;
        Cut cut = Cut::None;
        Input cmd = path.read(j, m, c, cut, use);
        int site = m.site;
        for (int n = 0; n < 2; n++) {
            j.step(c, m, cmd, n ? Cut::None : cut, !n && use);
            cmd.dash = cmd.tap = false;
            c.sounds = 0;
        }
        if (m.site != site)
            entries++;
        assert(!j.failed && m.x >= Motion::half && m.x <= room - Motion::half);
        if (c.boss.state == Guardian::Gone) {
            assert(j.flags == 63 && j.visits == 1023 && j.checkpoint == Vigil && c.life.maximum == 6);
            assert(c.life.alive() && j.journal.current.revision >= 9);
            j.step(c, m, {}, Cut::None, true);
            settle(j, c, m);
            assert(m.site == Vigil);
            Journey loaded;
            Combat next;
            loaded.begin(next, m, folder);
            settle(loaded, next, m);
            assert(loaded.flags == 63 && next.life.maximum == 6 && m.site == Vigil);
            loaded.enter(next, m, Choir, 210, 900, false);
            assert(next.cleared());
            loaded.enter(next, m, Garden, 2280, 470, false);
            assert(!loaded.near(m));
            printf("Input replay: 10 rooms, %d transitions, %d frames to victory, 2 seals, secret, duo, "
                   "Guardian, rest and persistent reload OK\n",
                   entries, k + 1);
            clearRecords();
            return;
        }
    }
    assert(false);
}
static void resources() {
    unsigned char bad[5] = {0, 0, 0, 5, 0}, dst[4];
    assert(!Scenery::unpack(bad, 5, dst, 4));
    bad[0] = 0xf0;
    assert(!Scenery::unpack(bad, 2, dst, 4));
    Room scene;
    assert(scene.init("assets/motion.bin"));
    Journey j;
    Motion m;
    Combat c;
    j.enter(c, m, Spring, 690, 900, true);
    for (int k = 0; k < 3; k++) {
        j.fade = Journey::span - k * 2;
        scene.explore(pixels, m, c, j);
        assert(!scene.ruins.failed && scene.ruins.ready == k + 1);
        assert(pixels[100] == 0xff080814u);
    }
    j.fade = 0;
    puts("Staged streaming: three updates under full fade, no visible partial frame OK");
    unsigned *first = nullptr;
    for (int i = 0; i < Count; i++) {
        for (int x : {54, 2350, 4586}) {
            j.enter(c, m, i, x, 900, true);
            m.camY = x == 2350 ? -460 : 0;
            c.lab.boxes = true;
            c.lab.shake = 12;
            c.shakeLife = 14;
            scene.draw(pixels, m, &c);
            Scenery::overlay(pixels, m, c, j);
            assert(!scene.ruins.failed);
            if (!first)
                first = scene.ruins.layers[0].data;
            if (i != Shrine)
                assert(scene.ruins.resident == i && scene.ruins.layers[0].data == first);
            else
                assert(!scene.ruins.layers[0].data && scene.ruins.resident < 0);
        }
    }
    puts("Scenery: 30 extreme views, 3 reused buffers, arena unload, broken blocks rejected OK");
}
int main() {
    saveTest();
    connectionTest();
    fullRun();
    resources();
}
