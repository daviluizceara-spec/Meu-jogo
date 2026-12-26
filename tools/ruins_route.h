#pragma once
#include "../journey.h"
#include "boss_route.h"
#include <vector>
#include <cassert>
#include <algorithm>
#include <cmath>
using namespace Ruins;

// Probe real jumps from standstill. Only connect surfaces when the avatar
// actually comes to rest with a whole footprint on the destination.
struct SurfaceGraph {
    struct Edge {
        int dest, x, axis, hold, run;
    };
    struct Surface {
        int left, right, y;
        std::vector<Edge> edges;
    };
    std::vector<Surface> rows;
    int find(float x, float y) const {
        for (int i = 0; i < (int)rows.size(); ++i)
            if (rows[i].y == y && rows[i].left <= x + .1f && rows[i].right >= x - .1f)
                return i;
        return -1;
    }
    void build(const Level &l) {
        for (int y = 272; y < l.h; y += 16) {
            int start = -1;
            for (int x = 48; x <= l.w; x += 16) {
                if (x <= l.w - 48 && l.supports(x, y)) {
                    if (start == -1)
                        start = x;
                } else if (start != -1) {
                    rows.push_back({start, x - 16, y, {}});
                    start = -1;
                }
            }
        }
        for (auto &src : rows) {
            int count = std::max(1, (src.right - src.left + 127) / 128);
            for (int k = 0; k <= count; k++)
                for (int axis : {1, -1})
                    for (int hold : {0, 50})
                        for (int run : {0, 30, 55, 85, 110, 140}) {
                            if (!run && !hold)
                                continue;
                            int x = src.left + k * (src.right - src.left) / count;
                            Motion m;
                            m.terrain = {l.count, l.blocks};
                            m.x = x;
                            m.y = src.y;
                            m.mapW = l.w;
                            m.mapH = l.h;
                            for (int i = 0; i < 280; i++) {
                                m.step({i < run ? float(axis) : 0.f, i < hold, false});
                                if (i >= run && m.grounded && m.vx == 0) {
                                    int dest = find(m.x, m.y);
                                    if (dest >= 0 && &rows[dest] != &src)
                                        src.edges.push_back({dest, x, axis, hold, run});
                                    break;
                                }
                            }
                        }
        }
    }
    std::vector<int> next(int from) const {
        std::vector<int> q{from}, first(rows.size(), -1);
        first[from] = -2;
        for (size_t n = 0; n < q.size(); ++n) {
            int cur = q[n];
            for (int i = 0; i < (int)rows[cur].edges.size(); ++i) {
                int v = rows[cur].edges[i].dest;
                if (first[v] != -1)
                    continue;
                first[v] = cur == from ? i : first[cur];
                q.push_back(v);
            }
        }
        return first;
    }
};
struct Expedition {
    Journey j;
    Combat c;
    Motion m;
    SurfaceGraph *graphs;
    int ticks = 0;
    void (*observe)(const Expedition &) = nullptr;
    explicit Expedition(SurfaceGraph *g, const char *dir) : graphs(g) {
        j.begin(c, m, dir);
        settle();
    }
    void tick(Input in = {}, Cut cut = Cut::None, bool use = false) {
        j.step(c, m, in, cut, use);
        ++ticks;
        if (observe)
            observe(*this);
        if (ticks % 2 == 0)
            c.sounds = 0;
        assert(c.life.alive() && !j.failed);
        assert(m.x >= 0 && m.y >= 272);
        if (!m.sanctum) {
            assert(m.x <= m.mapW && m.y <= m.mapH);
            assert(m.x >= m.cam && m.x <= m.cam + 2880 && m.y >= m.camY && m.y <= m.camY + 1620);
        }
        for (auto b : m.layout())
            assert(b.ledge || !m.overlap(b) || m.y <= b.y || m.y - Motion::tall >= b.y + b.h);
    }
    void settle() {
        for (int k = 0; k < 220 && (j.fade || j.wait || c.freeze || m.stun || c.action.kind != Cut::None);
             ++k)
            tick();
        assert(!j.fade && !j.wait);
    }
    void command(Input in) {
        while (c.freeze)
            tick();
        Cut cut = Cut::None;
        float d = c.foe.x - m.x, dy = c.foe.y - m.y;
        if (c.nacar.alive() && (!c.foe.alive() || fabs(c.nacar.x - m.x) < fabs(d))) {
            d = c.nacar.x - m.x;
            dy = c.nacar.y - m.y;
        }
        if ((c.foe.alive() || c.nacar.alive()) && fabs(d) < 348 && !m.stun && c.action.kind == Cut::None &&
            dy > -540 && dy < 250)
            cut = dy < -300 ? Cut::Up : dy > 0 ? Cut::Down : Cut::Across;
        tick(in, cut);
    }
    void walk(int x, int y) {
        for (int i = 0; i < 1800; i++) {
            float d = x - m.x;
            if (!m.grounded || m.y != y || m.stun)
                return;
            if (fabs(d) < .12f && fabs(m.vx) < .5f)
                return;
            command({limit((d - m.vx * .039f) / 54, -1, 1), false, false});
        }
    }
    void go(int x, int y) {
        auto &g = graphs[m.site];
        int end = g.find(x, y);
        assert(end >= 0);
        for (int n = 0; n < 65; n++) {
            for (int i = 0; i < 500 && (!m.grounded || m.stun || c.freeze); i++)
                tick();
            int start = g.find(m.x, m.y);
            if (start < 0) {
                float best = 1e5;
                for (auto &row : g.rows)
                    if (row.y == m.y) {
                        float p = limit(m.x, row.left, row.right);
                        if (fabs(p - m.x) < best) {
                            best = fabs(p - m.x);
                            start = g.find(p, row.y);
                        }
                    }
                assert(start >= 0);
            }
            if (start == end) {
                walk(x, y);
                if (fabs(m.x - x) < 24 && m.y == y && m.grounded)
                    return;
                continue;
            }
            int i = g.next(start)[end];
            assert(i >= 0);
            auto &row = g.rows[start];
            auto edge = row.edges[i];
            walk(edge.x, row.y);
            if (!m.grounded || fabs(m.x - edge.x) > 2 || m.stun || m.y != row.y)
                continue;
            for (int k = 0; k < 280; k++) {
                command({k < edge.run ? float(edge.axis) : 0.f, k < edge.hold, false});
                if (k >= edge.run && m.grounded && m.vx == 0)
                    break;
            }
        }
        fprintf(stderr, "stuck %d at %.1f %.1f -> %d %d\n", m.site, m.x, m.y, x, y);
        abort();
    }
    void use(Feature f, int id = 0) {
        auto p = level(m.site).find(f, id);
        assert(p);
        go(p->x, p->y);
        settle();
        assert(j.near(m) == p);
        tick({}, Cut::None, true);
        settle();
        if (f == Exit)
            assert(m.site == p->target);
        fprintf(stderr, "%d %s at %.0f %.0f hp=%d flags=%d\n", ticks, level(m.site).name, m.x, m.y, c.life.hp,
                j.flags);
    }
    void cross(int id) { use(Exit, id); }
    void choir() {
        go(2200, 2608);
        for (int k = 0; k < 2100 && !(j.flags & Chorus); ++k) {
            bool pick = c.foe.alive();
            float d = (pick ? c.foe.x : c.nacar.x) - m.x;
            command({limit(d / 147, -1, 1), false, false});
        }
        assert(j.flags & Chorus);
    }
    void boss() {
        use(Throne);
        assert(m.sanctum);
        for (int k = 0; k < 9000 && !(j.flags & Victory); k++) {
            Cut cut = Cut::None;
            Input in = bossRoute(c, m, cut);
            tick(in, cut);
        }
        settle();
        assert((j.flags & Victory) && !m.sanctum);
    }
};
