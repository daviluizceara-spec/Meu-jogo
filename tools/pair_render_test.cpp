#include "../room.h"
#include "pair_route.h"
#include <cassert>
#include <cstdio>

static unsigned pixels[width * height];
int main() {
    Room scene;
    assert(scene.init("assets/motion.bin"));
    Combat c;
    Motion m;
    c.restart(m, true, true);
    c.lab.foeHud = 1;
    c.lab.boxes = true;
    int states = 0, frames = 0;
    for (int k = 0; k < pairFrames; k++) {
        Cut cut = Cut::None;
        auto cmd = pairRoute(k, cut);
        for (int i = 0; i < 2; ++i) {
            c.step(m, cmd, i ? Cut::None : cut);
            cmd.dash = false;
        }
        const auto &n = c.nacar;
        int bit = 1 << n.phase;
        if (states & bit && !n.dangerous() && n.phase != Nacar::Shatter)
            continue;
        c.lab.open = frames % 2;
        scene.draw(pixels, m, &c);
        states |= bit;
        frames++;
    }
    assert(states == 1023 && c.cleared());
    printf("%d paired arena frames with collision overlays covering all 10 Nacar states OK\n", frames);
}
