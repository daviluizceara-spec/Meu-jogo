// Offline audit of the same LDtk loader used by the game.
#include "../ldtk.h"
#include <cstdio>
int main(int argc, char **argv) {
    using namespace Ruins;
    if (!world().load(argc > 1 ? argv[1] : "ldtk/Ruinas-do-Silencio.ldtk"))
        return 1;
    for (int id = 0; id < Count; id++) {
        const Level &l = level(id);
        printf("%c %s %d x %d, %d blocks, %d points\n", 'A' + id, l.name, l.w, l.h, l.count, l.n);
        for (int j = 0; j < l.n; j++) {
            auto &p = l.points[j];
            if (p.kind == Exit && p.target >= 0)
                printf("  %02d (%d,%d) -> %c (%d,%d) lock=%d\n", p.id, p.x, p.y, 'A' + p.target, p.spawn,
                       p.elevation, p.lock);
        }
    }
}
