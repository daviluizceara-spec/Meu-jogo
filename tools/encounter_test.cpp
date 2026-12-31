#include "../combat.h"
#include <cassert>
#include <cstdio>

static void cover() {
    Motion m;
    const Block wall{1100, 0, 16, 1400, false};
    m.mapW = 4600;
    m.terrain = {1, &wall};
    m.x = 960;
    m.y = 900;
    Vespera v;
    v.x = 1220;
    assert(!Encounter::present(m, {v.x, v.y}, Encounter::moth));
    for (int i = 0; i < 140; ++i)
        assert(!v.step(m) && !v.committed());

    float x = 1370, y = 700;
    assert(Encounter::fly(m, {890, 650}, x, y, Encounter::jelly) == Encounter::Wall);
    assert(x == wall.x - Encounter::jelly.bodyX && y == 700);

    Combat c;
    c.nacar.x = 1040;
    c.nacar.y = 730;
    c.nacar.face = 1;
    c.nacar.phase = Nacar::Jet;
    c.nacar.age = 6;
    m.x = 1170;
    c.incoming(c.nacar, m, 9);
    assert(c.life.hp == c.life.maximum && !c.nacar.spent);

    m.terrain = {};
    m.arena = true;
    m.cam = 1360;
    m.x = 1490;
    v.x = 1090;
    v.y = 685;
    v.enter(Vespera::Hunt);
    Nacar n;
    n.x = 1060;
    n.y = 660;
    n.enter(Nacar::Pursue);
    assert(!Encounter::present(m, {n.x, n.y}, Encounter::jelly));
    assert(!Encounter::present(m, {v.x, v.y}, Encounter::moth));
    for (int i = 0; i < 19; ++i) {
        v.step(m);
        n.step(m, v, true);
        assert(!v.committed() && !n.committed());
    }
}

static void spaceAfterHit() {
    Motion m;
    m.mapW = 4600;
    m.arena = true;
    m.x = 1120;
    Vespera moth;
    moth.hp = 0;
    Nacar n;
    n.x = 900;
    n.y = n.goalY = 690;
    n.origin = 780;
    n.goalX = 1150;
    n.enter(Nacar::Jet);
    n.age = Nacar::rush - 1;
    n.spent = true;
    n.step(m, moth, true);
    assert(n.phase == Nacar::Recoil && n.breath > 0);
    for (int tick = 0, span = n.breath; tick + 1 < span; ++tick) {
        n.step(m, moth, true);
        assert(!n.committed());
    }
    assert(n.phase == Nacar::Drift);
}

int main() {
    cover();
    spaceAfterHit();
    puts("Flight sweep, opaque cover, offscreen tells, post-hit retreat OK");
}
