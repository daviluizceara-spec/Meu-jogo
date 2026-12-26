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
void testDoors() {
    int total = 0, blocked = 0;
    for (int site = 0; site < Count; site++) {
        auto &l = level(site);
        for (int q = 0; q < l.n; q++) {
            const auto &d = l.points[q];
            if (d.kind != Exit)
                continue;
            Journey j;
            Combat c;
            Motion m;
            assert(j.journal.open(dir));
            j.enter(c, m, site, d.x, d.y, true);
            if (d.lock || d.target < 0) {
                j.step(c, m, {}, Cut::None, true);
                assert(!j.leaving);
                ++blocked;
            }
            if (d.target < 0)
                continue;
            j.flags = d.lock == Gate || d.lock == Passage ? d.lock : Clasp;
            c.life.hp = 3;
            c.life.energy = 5;
            j.step(c, m, {}, Cut::None, true);
            assert(j.leaving);
            for (int i = 0; i < 65; ++i)
                j.step(c, m, {}, Cut::None, false);
            assert(m.site == d.target && m.grounded && m.x == d.spawn && m.y == d.elevation && !j.fade);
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
    assert(!j.commit(Canal, 0) && !j.commit(Bell, 128));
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

// State = room and persistent unlocks. Treat collection and HP as independent
// of doors and prove that adding more unlocks never strands a player.
void progression() {
    auto flood = [](int seed) {
        std::vector<int> q{seed};
        bool seen[128 * Count]{};
        seen[seed] = true;
        for (size_t k = 0; k < q.size(); ++k) {
            int site = q[k] % Count, flags = q[k] / Count;
            auto &l = level(site);
            if (site == Shrine)
                assert(flags & (Clasp | Chorus));
            for (int i = 0; i < l.n; ++i) {
                auto &p = l.points[i];
                int next = q[k];
                if (p.kind == Objective || p.kind == Lever)
                    next = site + (flags | p.lock) * Count;
                if (p.kind == Exit && p.open(flags))
                    next = p.target + flags * Count;
                if (!seen[next]) {
                    q.push_back(next);
                    seen[next] = true;
                }
            }
        }
        return q;
    };
    auto reached = flood(Spring);
    assert(reached.size() == 156);
    for (int seed : reached) {
        bool home = false, end = false;
        for (int q : flood(seed)) {
            home |= q % Count == Spring;
            end |= q % Count == Shrine;
        }
        assert(home && end);
    }
    puts("156 reachable room/unlock states, all can return to A and reach J. No premature boss access.");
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
    fwrite(mapStart, 1, 4000, f);
    fclose(f);
    assert(!external.load("build/test-save/broken.ldtk"));
    std::remove("build/test-save/broken.ldtk");
    puts("Embedded and external collisions match, truncated map rejected");
}

int main(int argc, char **argv) {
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
            for (int v : first)
                if (v == -1)
                    miss++;
        }
        printf("%s %zu surfaces, %d missing paths\n", l.name, g.rows.size(), miss);
        fflush(stdout);
        n += g.rows.size();
        assert(miss == 0);
    }
    clear();
    if (argc <= 1 || argv[1][0] == 'a') {
        Expedition a(graphs, dir);
        a.cross(1);
        a.cross(3);
        a.use(Objective);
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
        b.cross(2);
        b.cross(6);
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
        assert(back.c.life.energy == 6);
        back.cross(6);
        back.cross(10);
        back.use(Seat);
        puts("Detour, hidden path, shortcut persistence, spring, sixth feather and alternate ascent OK");
    }
    clear();
    testDoors();
    mobility();
    saves();
    clear();
    printf("%d surfaces verified\n", n);
}
