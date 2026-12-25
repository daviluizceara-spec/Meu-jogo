#include "../room.h"
#include <assert.h>
#include <chrono>
static unsigned fb[width * height];
Input script(int k) {
    float axis = k < 36 ? 0 : k < 144 ? .4f : k < 505 ? 1.f : k < 560 ? 0 : k < 690 ? -1.f : 0;
    bool jump = (k >= 75 && k < 78) || (k >= 158 && k < 192) || (k >= 212 && k < 249) ||
                (k >= 274 && k < 311) || (k >= 390 && k < 414) || (k >= 452 && k < 462) ||
                (k >= 636 && k < 679);
    return {axis, jump, false};
}
int main(int argc, char **argv) {
    Room room;
    assert(room.init("assets/motion.bin"));
    Motion m;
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
