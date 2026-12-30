#include <SDL2/SDL.h>
#include "../ldtk.h"
#include "../room.h"
#include "ruins_route.h"
#include <cassert>
#include <cstdio>

static Room scene;
static unsigned pixels[width * height];

static int roomId(int serial) {
    char key[32];
    snprintf(key, sizeof key, "teste.sala%02d", serial);
    int id = world().find(key);
    assert(world().contains(id));
    return id;
}

static const Point &door(int id, Side side) {
    const auto &room = level(id);
    for (int i = 0; i < room.n; ++i)
        if (room.points[i].kind == Exit && room.points[i].side == side) return room.points[i];
    abort();
}

static void walkToDoor(Journey &j, Combat &c, Motion &m, const Point &p) {
    m.x = p.x + (p.side == Left ? 107 : -107);
    m.y = p.y;
    m.grounded = true;
    m.vx = 0;
    for (int tick = 0; tick < 90 && !j.leaving; ++tick)
        j.step(c, m, outward(p), Cut::None, false);
}

static void cross(Journey &j, Combat &c, Motion &m, Side side) {
    auto &p = door(m.site, side);
    walkToDoor(j, c, m, p);
    assert(j.leaving && j.destination == p.target);
    for (int tick = 0; tick < 70; ++tick) j.step(c, m, {}, Cut::None, false);
    assert(m.site == p.target && !j.leaving && !j.crossing);
    assert(fabsf(m.x - p.spawn) < 110 && m.y == p.elevation && m.grounded);
}

int main(int argc, char **argv) {
    assert(argc == 2 && SDL_Init(0) == 0);
    const std::string path = argv[1];
    auto load = [&](const char *name) { return world().load((path + "/" + name + ".ldtk").c_str()); };
    assert(load("world"));
    assert(world().rooms.size() == 36 && world().regions.size() == 3);
    for (const auto &region : world().regions) assert(region.rooms.size() == 12);
    int first = roomId(0);
    assert(world().start == first && level(first).w == 2 * Motion::viewW);
    for (const char *name : {"missing-room", "missing-arrival", "wrong-region", "duplicate"})
        assert(!load(name) && world().start == first && world().rooms.size() == 36);
    puts("36 rooms, 3 regions; invalid LDtk loads preserve the active world");

    const auto folder = path + "/saves";
    const auto incompatible = folder + "/mundo-0.sav";
    if (auto f = fopen(incompatible.c_str(), "wb")) {
        fputs("invalid development record", f);
        fclose(f);
    } else abort();

    Journey j;
    Motion m;
    Combat c;
    j.begin(c, m, folder.c_str());
    assert(!j.journal.current.valid() && m.site == first && !m.powers);
    j.fade = 0;
    assert(scene.init("assets/motion.bin"));
    m.x = 5000;
    m.followMap(true);
    assert(m.cam > 2000 && m.cam <= level(first).w - Motion::viewW);
    scene.explore(pixels, m, c, j);
    for (int i = 1; i < 12; ++i) {
        cross(j, c, m, Right);
        assert(m.site == roomId(i));
        scene.explore(pixels, m, c, j);
    }
    auto &gate = door(m.site, Right);
    assert(!gate.visible(0,&j.journal.events) && gate.key == "teste.p11");
    walkToDoor(j, c, m, gate);
    assert(!j.leaving && m.site == roomId(11));
    m.x = 1024;
    m.y = 640;
    m.vx = 0;
    m.grounded = true;
    j.step(c, m, {}, Cut::None, true);
    assert(j.journal.events.count("teste.comporta") && !j.failed);
    for (int i = 12; i < 36; ++i) {
        if (i == 24) {
            auto &abilityGate = door(m.site, Right);
            assert(!Crossing::available(abilityGate,0,m.powers,&j.journal.events));
            j.learn(c,m,Abilities::Dash);
            assert(Crossing::available(abilityGate,0,m.powers,&j.journal.events));
        }
        cross(j, c, m, Right);
        assert(m.site == roomId(i));
        scene.explore(pixels, m, c, j);
    }
    assert(j.visits.size() == 36 && j.journal.events.count("descoberta.teste.p11"));
    cross(j, c, m, Right);
    assert(m.site == first);
    cross(j, c, m, Left);
    assert(m.site == roomId(35));
    scene.explore(pixels, m, c, j);
    auto &last = level(m.site);
    assert(world().regions[last.region].key == "teste.regiao2");
    int originalLast = m.site;
    m.x = 512;
    m.vx = 0;
    j.step(c, m, {}, Cut::None, true);
    assert(j.checkpoint == m.site && !j.failed);
    j.flags |= Feather | Echo;
    j.learned |= Abilities::Dash | Abilities::Vertical;
    for (int i = 0; i < 80; ++i) j.journal.events.insert("teste.evento." + std::to_string(i));
    assert(j.journal.commit(m.site, j.flags, 7, j.learned, 4));
    puts("37 player-driven crossings, 36 rooms drawn, cross-region round trip, camera, gates and seat OK");

    assert(load("reordered") && roomId(35) != originalLast);
    Journey returned;
    Motion hero;
    Combat fight;
    returned.begin(fight, hero, folder.c_str());
    assert(hero.site == roomId(35) && returned.checkpoint == hero.site);
    assert(returned.visits.size() == 36 && returned.visited(roomId(0)));
    assert(returned.journal.current.story() == 7 && returned.journal.current.inactive() == 4);
    assert(returned.flags == (Feather | Echo) && fight.life.maximum == 6);
    assert(hero.knows(Abilities::Dash | Abilities::Vertical | Abilities::Pogo) && !hero.knows(Abilities::Echo));
    const auto &reopened = door(roomId(11), Right);
    assert(reopened.key == "teste.p11" && reopened.target == roomId(12));
    assert(Crossing::available(reopened, 0, 0, &returned.journal.events));
    assert(reopened.visible(0, &returned.journal.events) && returned.journal.events.size() == 82);
    assert(returned.journal.restart());
    returned.enterSaved(fight, hero);
    assert(hero.site == roomId(0) && returned.visits.size() == 1 &&
           !returned.flags && !hero.powers && returned.journal.events.empty());
    puts("Stable checkpoint, discoveries, quest bits, abilities and inventory survive room/region/point reordering; restart resets campaign");
    SDL_Quit();
}
