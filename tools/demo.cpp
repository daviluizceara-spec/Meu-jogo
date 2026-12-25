#include "../room.h"
#include "route.h"
#include <assert.h>
#include <chrono>
static unsigned fb[width * height];
int main(int argc, char **argv) {
    Room room;
    assert(room.init("assets/motion.bin"));
    Motion m;
    m.x = 215;
    double cost = 0;
    for (int k = 0; k < 750; k++) {
        auto in = script(k);
        auto jumps = m.launches, lands = m.landings;
        m.step(in);
        m.step(in);
        if (jumps != m.launches || lands != m.landings || k % 30 == 0 || argc == 3)
            fprintf(stderr, "%3d x=%4.0f y=%4.0f screen %.0f %.0f vx=%4.0f %s\n", k, m.x, m.y, m.x - m.cam,
                    m.y - m.camY, m.vx,
                    jumps != m.launches   ? "UP"
                    : lands != m.landings ? "LAND"
                                          : "");
        if (argc == 1 || (argc == 3 && (k < atoi(argv[1]) || k > atoi(argv[2]))))
            continue;
        auto now = std::chrono::steady_clock::now();
        room.draw(fb, m);
        cost += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - now).count();
        fwrite(fb, 4, width * height, stdout);
    }
    fprintf(stderr, "draw time %.3f ms total\n", cost);
}
