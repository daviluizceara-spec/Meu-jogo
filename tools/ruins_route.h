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
        // Full grid samples sit one unit inside the 47-unit wall contact.
        constexpr float contact = 1.01f;
        for (int i = 0; i < (int)rows.size(); ++i)
            if (rows[i].y == y && rows[i].left <= x + contact && rows[i].right >= x - contact)
                return i;
        return -1;
    }
    void build(const Level &l, Abilities::Mask powers = Abilities::moves) {
        std::vector<int> heights;
        for (int i=0;i<l.count;++i)
            if (l.blocks[i].y>=272 && l.blocks[i].y<l.h) heights.push_back(l.blocks[i].y);
        std::sort(heights.begin(),heights.end());
        heights.erase(std::unique(heights.begin(),heights.end()),heights.end());
        for (int y : heights) {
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
                            m.powers = powers;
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
inline Input outward(const Point &p){
    Input in{p.side==Left?-1.f:p.side==Right?1.f:0.f,p.side==Top,false}; in.down=p.side==Bottom; return in;
}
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
        for (int i = 0; i < 1800 && !j.leaving; i++) {
            float d = x - m.x;
            if (!m.grounded || m.y != y || m.stun)
                return;
            if (fabs(d) < .12f && fabs(m.vx) < .5f)
                return;
            command({limit((d - m.vx * .039f) / 54, -1, 1), false, false});
        }
    }
    void go(int x, int y) {
        int source=m.site;
        auto &g = graphs[m.site];
        int end = g.find(x, y);
        assert(end >= 0);
        for (int n = 0; n < 65; n++) {
            for (int i = 0; i < 500 && (!m.grounded || m.stun || c.freeze); i++)
                tick();
            if(j.leaving || source!=m.site)return;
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
                if(j.leaving || m.site!=source)return;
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
        if(f==Exit&&j.interactives.blocks(*p)){
            const int sign=p->side==Right?1:-1;
            const auto &wall=j.interactives.props[j.interactives.gate];
            go(wall.x-sign*116,p->y);
            settle();
            for(int attack=0;attack<3;attack++){
                tick({float(sign)},Cut::Across);
                settle();
            }
            for(int t=0;t<16&&j.interactives.closed();t++)tick();
            assert(!j.interactives.closed());
        }
        go(p->x, p->y);
        settle();
        if(f==Exit){
            for(int i=0;i<100 && !j.leaving && m.site!=p->target;i++)tick(outward(*p));
        }else{
            if(j.near(m)!=p)fprintf(stderr,"expected %d site%d at %.0f %.0f target %d %d\n",f,m.site,m.x,m.y,p->x,p->y);
            assert(j.near(m) == p);
            tick({}, Cut::None, true);
        }
        settle();
        if(f==Exit && m.site!=p->target)fprintf(stderr,"connection %d got %d at %.0f %.0f expected %d\n",id,m.site,m.x,m.y,p->target);
        if (f == Exit)
            assert(m.site == p->target);
        fprintf(stderr, "%d %s at %.0f %.0f hp=%d flags=%d\n", ticks, level(m.site).name, m.x, m.y, c.life.hp,
                j.flags);
    }
    void cross(int id) { use(Exit, id); }
    void discover(Abilities::Power power) {
        assert(!(j.known() & power));
        for (auto &d : Progression::discoveries) {
            if (d.site != m.site || d.power != power) continue;
            auto p = d.anchor();
            assert(p);
            go(p->x,p->y);
            settle();
            assert(j.nearAbility(m) == &d);
            tick({},Cut::None,true);
            assert(j.known() & power);
            return;
        }
        assert(false);
    }
    void bells() {
        use(Chimes);
        for (int i = 1; i <= 3; i++) {
            auto p = level(Bell).find(BellStep, i);
            go(p->x, p->y);
            fprintf(stderr, "bell %d tick %d time %d note %d\n", i, ticks, j.timer, j.note);
            assert(j.note >= i);
        }
        assert(j.flags & Chime);
    }
    void flight() {
        use(Launch);
        for (int i = 0; i < 135; i++)
            tick({i < 125 ? 1.f : 0.f, i < 60, false, i == 53});
        fprintf(stderr, "flight %d at %.0f %.0f flags %d\n", ticks, m.x, m.y, j.flags);
        assert(j.flags & Wind);
    }
    void secret(Feature kind) {
        auto p = level(m.site).find(kind);
        int bit = kind == Crystal ? Glass : Echo;
        go(p->x + (kind == Crystal ? 116 : 62), p->y);
        settle();
        for (int i = 0; i < 12; ++i)
            tick({-.2f});
        for (int i = 0; i < 18; ++i)
            tick();
        assert(!(j.flags & bit));
        tick({}, kind == Crystal ? Cut::Across : Cut::Up);
        for (int i = 0; i < 60; i++)
            tick();
        fprintf(stderr, "secret %d at %.0f %.0f flags %d\n", ticks, m.x, m.y, j.flags);
        assert(j.flags & bit);
    }
    void choir() {
        const auto *foe=level(m.site).find(Moth);
        assert(foe);
        go(foe->x+88,foe->y);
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

// Input replay shared by regression tests and the capture tool.
inline void collect(Expedition &a) {
    a.discover(Abilities::Dash);
    a.use(Lift);
    assert(!a.j.leaving && a.m.y == level(Spring).find(Lift)->y);
    a.use(Dock);
    assert(a.m.site == Spring && !a.j.flags);
    a.cross(1);
    a.use(Chimes);
    for (int i = 0; i <= Journey::bellTime; ++i)
        a.tick();
    assert(!a.j.timer && !a.j.flags);
    a.bells();
    a.use(Seat);
    assert(a.c.life.energy == Vitality::capacity);
    a.cross(5);
    a.use(Launch);
    for (int i = 0; i < 130; i++)
        a.tick({0, i < 50, false});
    assert(!a.j.timer && !(a.j.flags & Wind));
    a.flight();
    a.cross(10);
    a.use(Dock);
    assert((a.j.flags & Ferry) && a.m.site == Vigil);
    a.use(Dock);
    assert(a.m.site == Spring);
    a.use(Dock);
    assert(a.m.site == Vigil);
    a.use(Dock);
    a.cross(2);
    a.secret(Crystal);
    a.use(Font);
    assert(a.c.life.healTicks() == 60);
    a.cross(6);
    a.discover(Abilities::Vertical);
    for (int i = 0; i < 3; i++) {
        a.tick();
        for (int k = 0; k < 61; k++)
            a.tick({0, false, false, false, false, true});
    }
    assert(a.c.life.hp == 5);
    a.cross(7);
    a.secret(Resonator);
    a.use(Lever);
    a.cross(14);
    a.cross(3);
    a.use(Objective);
    a.cross(13);
    a.use(Relic);
    a.use(Lever);
    a.cross(15);
    a.cross(11);
    a.boss();
    assert(a.m.twinDash);
    a.cross(12);
    a.use(Dock);
    a.use(Lift);
    a.use(Crest);
    assert(a.c.life.maximum == 7);
    a.use(Balcony);
    assert(a.m.y == level(Spring).find(Lift)->y);
}
