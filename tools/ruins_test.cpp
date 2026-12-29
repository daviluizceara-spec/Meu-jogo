#include "../ldtk.h"
#include "ruins_route.h"
#include <cstdio>
#include <cstdlib>
static SurfaceGraph graphs[Count];
static const char *dir = "build/test-save";
void clear() {
    for (int i = 0; i <= 1; i++) {
        char path[90];
        snprintf(path, sizeof path, "%s/ruinas-%d.sav", dir, i);
        std::remove(path);
    }
}
void powers() {
    clear();
    // The previous build's two-slot records are still valid after expanding the mask.
    Journal j;
    assert(j.open(dir));
    Journal::Record old;
    old.format = 0x12555254;
    old.flags = Victory | Feather | Clasp;
    old.revision = 1;
    old.check = old.sum();
    assert(j.transfer(old, 1, true));
    Expedition legacy(graphs, dir);
    assert(legacy.m.twinDash && legacy.c.life.maximum == 6 && !legacy.m.swift && !legacy.c.life.quick);
    auto &a = legacy;
    a.use(Lift);
    a.use(Crest);
    assert(a.c.life.maximum == 7);
    a.use(Balcony);
    a.use(Lift);
    assert(!a.j.near(a.m) || a.j.near(a.m)->kind == Balcony);
    a.go(161 * 16, 30 * 16);
    assert(!a.j.near(a.m));
    a.tick({}, Cut::None, true);
    assert(a.c.life.maximum == 7);
    clear();
    // Reverse acquisition order from a low-route victory without a Garden visit.
    assert(j.commit(Spring, Victory | Chorus,0,Abilities::legacy,0));
    Expedition first(graphs, dir);
    first.use(Lift);
    first.use(Crest);
    assert(first.c.life.maximum == 6);
    first.use(Balcony);
    first.cross(1);
    first.cross(3);
    first.cross(13);
    first.use(Relic);
    assert(first.c.life.maximum == 7);
    puts("Stone plume before Garden feather OK");
    clear();
    // A drop in the Abismo is long enough for three attempts. Landing resets the charge.
    for (int bits : {0, int(Wind), int(Victory), Wind | Victory}) {
        Journey game;
        Motion m;
        Combat c;
        game.flags = bits;
        game.learned = Abilities::legacy;
        game.enter(c, m, Steps, 106 * 16, 74 * 16, true);
        int count = 0;
        for (int i = 0; i < 194; i++) {
            bool press = i == 10 || i == 51 || i == 92;
            game.step(c, m, {0, i < 55, false, press}, Cut::None, false);
            if (m.started && m.airDash) {
                ++count;
                assert(m.cooldown == (bits & Wind ? 29 : 39));
            }
            if (i == 93)
                assert(count == ((bits & Victory) ? 2 : 1));
        }
        assert(m.grounded && !m.airUsed && !m.secondUsed);
    }
    Journey game;
    Motion m;
    Combat c;
    game.flags = Glass | Echo;
    game.enter(c, m, Spring, 624, 1456, true);
    c.life.hp--;
    for (int i = 0; i < 59; i++)
        game.step(c, m, {0, false, false, false, false, true}, Cut::None, false);
    assert(c.life.hp == 4);
    game.step(c, m, {0, false, false, false, false, true}, Cut::None, false);
    assert(c.life.hp == 5 && !c.life.energy);
    game.enter(c, m, Bridge, 240, 1184, true);
    c.life.energy = 0;
    c.foe.phase = Vespera::Fall;
    c.foe.hp = 0;
    for (int i = 0; i < 240; i++)
        game.step(c, m, {}, Cut::None, false);
    assert(c.foe.phase == Vespera::Gone && c.life.energy == 2);
    game.flags |= Chorus;
    game.enter(c, m, Choir, 240, 2144, false);
    game.step(c, m, {}, Cut::None, false);
    assert(c.life.energy == 2);
    puts("01.12 migration, unique Plume, one/two air dashes, recharge, 60-tick heal and no phantom Echo OK");
}
void optional() {
    clear();
    Expedition a(graphs, dir);
    collect(a);
    Expedition b(graphs, dir);
    assert(b.j.flags == a.j.flags && (b.j.flags | Chorus) == Limit - 1);
    assert(b.c.life.maximum == 7 && b.c.life.quick && b.m.twinDash && b.m.swift);
    b.use(Seat);
    assert(b.c.life.energy == 6 && b.c.life.quick);
    // Finish the objective skipped on the way up, after reloading the victory.
    b.cross(5);
    b.cross(8);
    b.choir();
    b.cross(9);
    b.use(Seat);
    Expedition complete(graphs, dir);
    assert(complete.j.flags == Limit - 1 && complete.m.site == Vigil);
    complete.use(Dock);
    assert(complete.m.site == Spring);
    complete.cross(1);
    complete.cross(14);
    complete.cross(15);
    complete.cross(13);
    assert(complete.m.site == Archive && complete.j.flags == Limit - 1);
    puts("Post-victory Coro, all 13 flags saved, return via all three shortcuts OK");
    puts("Both trials failed, retried and won. Ferry both ways, glass, echo, Garden, victory, lift, 7 HP and "
         "reload OK");
}
void testDoors() {
    int total = 0, blocked = 0;
    for (int site = 0; site < Count; site++) {
        auto &l = level(site);
        for (int q = 0; q < l.n; q++) {
            const auto &d = l.points[q];
            if (d.kind != Exit)
                continue;
            Journey j;
            j.learned = Abilities::legacy;
            Combat c;
            Motion m;
            assert(j.journal.open(dir));
            if(d.hidden)j.flags|=Discovered; // Closed secret and break are exercised by interativos_test.
            j.enter(c, m, site, d.x, d.y, true);
            if (d.lock || d.target < 0) {
                for(int i=0;i<40;i++)j.step(c,m,outward(d),Cut::None,false);
                assert(!j.leaving && m.site==site);
                j.enter(c,m,site,d.x,d.y,true);
                ++blocked;
            }
            if (d.target < 0)
                continue;
            j.flags |= d.lock == Gate || d.lock == Passage ? d.lock : Clasp;
            c.life.hp = 3;
            c.life.energy = 5;
            for(int t=0;t<50 && !j.leaving;t++)j.step(c,m,outward(d),Cut::None,false);
            assert(j.leaving);
            for (int i = 0; i < 65; ++i)
                j.step(c, m, {}, Cut::None, false);
            assert(m.site == d.target && fabs(m.x-d.spawn)<32 && fabs(m.y-d.elevation)<130 && !j.fade);
            assert(c.life.hp == 3 && c.life.energy == 5);
            total++;
        }
    }
    assert(total == 29 && blocked == 9);
    printf("%d directed portal transfers, %d locked or one-way checks OK\n", total, blocked);
}
void mobility() {
    Motion m;
    Journey j;
    j.learned = Abilities::legacy;
    Combat c;
    j.enter(c, m, Steps, 108 * 16, 74 * 16, true);
    // A long crossing over the upper split to Vigil, with a lower recovery ledge.
    bool air = false;
    for (int i = 0; i < 135; ++i) {
        j.step(c, m, {i < 125 ? 1.f : 0.f, i < 60, false, i == 53}, Cut::None, false);
        air |= m.burst && m.airDash;
    }
    printf("dash landing %.0f %.0f\n", m.x, m.y);
    assert(air && m.x >= 146 * 16 && m.grounded && m.y == 74 * 16);
    j.enter(c, m, Spring, 24 * 16, 91 * 16, true);
    j.step(c, m, {1, false, false, true}, Cut::None, false);
    assert(m.started && !m.airDash);
    j.enter(c, m, Spring, 8 * 16, 91 * 16, true);
    for (int i = 0; i < 80; i++)
        j.step(c, m, {-1, true, false}, Cut::None, false);
    assert(m.wall && m.vy <= 185);
    j.step(c, m, {-1, false, false}, Cut::None, false);
    j.step(c, m, {-1, true, false}, Cut::None, false);
    assert(m.kicked && m.vx > 0);
    puts("Ground dash, air dash, wall slide and kick OK");
}
void saves() {
    clear();
    Journal j;
    assert(j.open(dir));
    assert(j.commit(Bell, Gate | Feather));
    assert(j.commit(Vigil, Chorus | Clasp));
    Expedition latest(graphs, dir);
    assert(latest.m.site == Vigil && latest.j.flags == (Chorus | Clasp));
    FILE *f = fopen("build/test-save/ruinas-0.sav", "wb");
    assert(f);
    fputs("short", f);
    fclose(f);
    Expedition backup(graphs, dir);
    assert(backup.m.site == Bell && backup.c.life.maximum == 6 && backup.j.flags == (Gate | Feather));
    assert(!j.commit(Canal, 0) && !j.commit(Bell, Limit));
    Journey fail;
    Motion m;
    Combat c;
    fail.begin(c, m, nullptr);
    fail.store(m);
    assert(fail.failed);
    clear();
    Expedition w(graphs, dir);
    w.use(Seat);
    w.cross(1);
    w.use(Seat);
    w.cross(5);
    for (int i = 0; i < 5; ++i) {
        w.j.step(w.c, w.m, {0, false, false, false, true}, Cut::None, false);
        for (int k = 0; k < 100; k++)
            w.j.step(w.c, w.m, {}, Cut::None, false);
    }
    for (int k = 0; k < 240; k++)
        w.j.step(w.c, w.m, {}, Cut::None, false);
    assert(w.c.life.alive() && w.m.site == Bell && w.m.x == level(Bell).find(Seat)->x);
    puts("Three rests, two records, fallback, invalid saves, unavailable storage and death return OK");
}

// State = sector and persistent flags. The upper chamber is sealed, even
// though it shares the LDtk level with the start. Reverse flood checks every
// reachable state without assuming resets, death or teleportation to a seat.
void progression() {
    constexpr int sectors = Count + 1;
    constexpr int rawStates = 8;
    std::vector<std::vector<int>> back(sectors * Limit * rawStates);
    std::vector<int> q{Spring};
    std::vector<char> seen(back.size());
    seen[Spring] = true;
    for (size_t k = 0; k < q.size(); ++k) {
        int site = q[k] % sectors, flags = q[k] / sectors % Limit;
        auto raw = Abilities::Mask(q[k] / (sectors * Limit));
        auto learned = Abilities::resolve(Progression::earned(flags,raw));
        if (site == Shrine)
            assert(flags & (Clasp | Chorus));
        if (site == Count || (flags & Plume))
            assert(flags & Victory);
        auto edge = [&](int to, int add = 0, Abilities::Mask power = 0) {
            int n = to + sectors * (flags | add) + sectors * Limit * (raw | power);
            if(n == q[k]) return;
            back[n].push_back(q[k]);
            if (!seen[n]) {
                seen[n] = true;
                q.push_back(n);
            }
        };
        if (site == Count) {
            edge(Spring);
            edge(Count, Plume);
            continue;
        }
        for (auto &d : Progression::discoveries) if (d.site == site && !(learned & d.power)) {
            const auto *p = d.anchor();
            assert(p && level(site).supports(p->x,p->y));
            auto def = Abilities::definition(d.power);
            if ((learned & def->needs) == def->needs) edge(site,0,d.power);
        }
        auto &l = level(site);
        for (int i = 0; i < l.n; ++i) {
            auto &p = l.points[i];
            switch (p.kind) {
            case Objective:
            case Lever:
                edge(site, p.lock);
                break;
            case Exit:
                if (Crossing::available(p,flags,site,learned))
                    edge(p.target, p.hidden ? Discovered : 0);
                break;
            case Dock:
                if (site == Vigil)
                    edge(site, Ferry);
                if (flags & Ferry)
                    edge(site == Vigil ? Spring : Vigil);
                break;
            case Lift:
                if (flags & Victory)
                    edge(Count);
                break;
            case Throne:
                edge(site, Victory);
                break;
            case Relic:
                edge(site, Feather);
                break;
            case Chimes:
                edge(site, Chime);
                break;
            case Launch:
                if (learned & Abilities::Dash) edge(site, Wind);
                break;
            case Crystal:
                edge(site, Glass);
                break;
            case Resonator:
                if (learned & Abilities::Vertical) edge(site, Echo);
                break;
            default:
                break;
            }
        }
    }
    for (int goal : {int(Spring), int(Shrine), int(Count), -1}) {
        std::vector<int> todo;
        std::fill(seen.begin(), seen.end(), 0);
        for (int state : q)
            if (goal == -1 ? state / sectors % Limit == Limit - 1 : state % sectors == goal) {
                seen[state] = true;
                todo.push_back(state);
            }
        for (size_t i = 0; i < todo.size(); ++i)
            for (int n : back[todo[i]])
                if (!seen[n]) {
                    seen[n] = true;
                    todo.push_back(n);
                }
        assert(todo.size() == q.size());
    }
    printf("%zu reachable room, ability and quest states: home, boss, sealed chamber and all rewards remain reachable\n", q.size());
}
void mapRead() {
    static World external;
    assert(external.load("ldtk/Ruinas-do-Silencio.ldtk"));
    for (int i = 0; i < Count; ++i) {
        auto &l = external.levels[i];
        auto &other = level(i);
        assert(l.w == other.w && l.h == other.h && l.count == other.count && l.n == other.n);
        for (int k = 0; k < l.count; k++) {
            Block a = l.blocks[k], b = other.blocks[k];
            assert(a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h && a.ledge == b.ledge);
        }
    }
    FILE *f = fopen("build/test-save/broken.ldtk", "wb");
    assert(f);
#ifdef PORTABLE
    Data map("ldtk/Ruinas-do-Silencio.ldtk");
    assert(map.left >= 4000);
    fwrite(map.bytes, 1, 4000, f);
#else
    fwrite(mapStart, 1, 4000, f);
#endif
    fclose(f);
    assert(!external.load("build/test-save/broken.ldtk"));
    std::remove("build/test-save/broken.ldtk");
    puts("Embedded and external collisions match, truncated map rejected");
}

int main(int argc, char **argv) {
#ifdef PORTABLE
    for (auto &r : gameData) {
        Data asset(r.path);
        FILE *file = fopen(r.path, "rb");
        assert(file && asset.left == size_t(r.rawSize));
        std::vector<unsigned char> expected(asset.left);
        assert(fread(expected.data(), 1, expected.size(), file) == expected.size());
        assert(fgetc(file) == EOF && !ferror(file));
        fclose(file);
        assert(!memcmp(asset.bytes, expected.data(), expected.size()));
        printf("%s: %d bytes identical\n", r.path, r.rawSize);
    }
#endif
    assert(world().load(nullptr));
    mapRead();
    progression();
    int n = 0;
    for (int r = 0; r < Count; ++r) {
        auto &g = graphs[r];
        auto &l = level(r);
        g.build(l);
        for (int k = 0; k < l.n; ++k) {
            auto p = l.points[k];
            if (p.kind != Jelly && p.kind != Floor)
                assert(g.find(p.x, p.y) >= 0);
        }
        int miss = 0;
        for (int a = 0; a < (int)g.rows.size(); ++a) {
            auto first = g.next(a);
            int loft = r == Spring ? g.find(l.find(Balcony)->x, l.find(Balcony)->y) : -1;
            auto inLoft = [&](int i) { return loft >= 0 && g.next(loft)[i] != -1; };
            for (int i = 0; i < int(first.size()); ++i)
                if ((first[i] != -1) != (inLoft(a) == inLoft(i))) {
                    if (!miss)
                        printf("bad %d,%d -> %d,%d\n", g.rows[a].left, g.rows[a].y, g.rows[i].left,
                               g.rows[i].y);
                    miss++;
                }
            if (loft >= 0) {
                assert(!inLoft(g.find(l.find(Start)->x, l.find(Start)->y)));
                assert(inLoft(g.find(l.find(Crest)->x, l.find(Crest)->y)));
            }
        }
        printf("%s %zu surfaces, %d missing paths\n", l.name, g.rows.size(), miss);
        fflush(stdout);
        n += g.rows.size();
        assert(miss == 0);
    }
    clear();
    if (argc <= 1 || argv[1][0] == 'a') {
        Expedition a(graphs, dir);
        assert(!a.m.powers && a.c.life.reserve == Abilities::baseLume);
        a.discover(Abilities::Dash);
        a.cross(1);
        a.cross(3);
        a.use(Objective);
        assert(a.m.knows(Abilities::Vertical));
        a.cross(4);
        a.cross(11);
        a.boss();
        assert(!(a.j.flags & Chorus));
        a.cross(12);
        Expedition file(graphs, dir);
        assert((file.j.flags & (Victory | Clasp)) == (Victory | Clasp));
        puts("upper OK");
    }
    clear();
    if (argc <= 1 || argv[1][0] == 'b') {
        Expedition b(graphs, dir);
        b.discover(Abilities::Dash);
        b.cross(2);
        b.cross(6);
        b.discover(Abilities::Vertical);
        b.cross(8);
        b.choir();
        b.cross(9);
        b.use(Seat);
        b.cross(12);
        b.boss();
        assert(!(b.j.flags & Clasp));
        b.cross(11);
        Expedition file(graphs, dir);
        assert((file.j.flags & (Victory | Chorus)) == (Victory | Chorus));
        puts("lower OK");
    }

    clear();
    if (argc <= 1 || argv[1][0] == 's') {
        Expedition t(graphs, dir);
        t.discover(Abilities::Dash);
        t.cross(1);
        t.cross(3);
        t.cross(13);
        t.use(Relic);
        t.use(Lever);
        t.cross(15);
        t.use(Lever);
        t.cross(14);
        assert(t.m.site == Bell && t.j.flags == (Gate | Passage | Discovered | Feather));
        Expedition back(graphs, dir);
        assert(back.c.life.maximum == 6 && back.j.flags == t.j.flags);
        back.cross(2);
        back.use(Font);
        assert(back.c.life.energy == Abilities::baseLume);
        back.cross(6);
        back.cross(10);
        back.use(Seat);
        puts("Detour, hidden path, shortcut persistence, spring, sixth feather and alternate ascent OK");
    }
    clear();
    powers();
    optional();
    clear();
    testDoors();
    mobility();
    saves();
    clear();
    printf("%d surfaces verified\n", n);
}
