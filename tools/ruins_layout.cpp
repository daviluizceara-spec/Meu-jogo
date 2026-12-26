#include "../region.h"
#include <cstdio>
int main() {
    using namespace Ruins;
    for (int id = Spring; id < Shrine; id++) {
        for (auto b : layouts[id])
            if (b.y > 0)
                printf("%d stone %d %d %d %d %d\n", id, b.x, b.y, b.w, b.h, int(b.ledge));
        for (auto d : doors)
            if (d.site == id)
                printf("%d feature %d %d %d\n", id, d.x, d.y, int(d.kind));
    }
}
