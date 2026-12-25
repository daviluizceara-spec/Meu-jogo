#include "../actor.h"
#include "route.h"
#include <cstdio>
#include <cassert>
#include <vector>
#include <algorithm>
static unsigned pixels[width * height];
int main() {
    Actor actor;
    assert(actor.load("assets/motion.bin"));
    Motion m;
    m.x = 215;
    int contacts = 0, detached = 0, poses = 0, stances = 0;
    float worst = 0, accel = 0, priorX = 0, priorY = 0, lastX = m.cam, lastY = m.camY;
    for (int i = 0; i < 1500; i++) {
        Motion prev = m;
        m.step(script(i / 2));
        for (int j = 0; j < 2; j++) {
            auto f = m.feet[j], p = prev.feet[j];
            if (f.planted && !p.planted)
                stances++;
            if (f.planted && p.planted && m.face == prev.face) {
                float drift = fabsf((m.x + m.face * f.offset) - (prev.x + prev.face * p.offset));
                worst = std::max(worst, drift);
                assert(f.lift == 0 && f.pitch == 0);
                contacts++;
            }
        }
        if (i % 2 == 0)
            continue;
        float dx = m.cam - lastX, dy = m.camY - lastY;
        lastX = m.cam;
        lastY = m.camY;
        accel = std::max(accel, hypotf(dx - priorX, dy - priorY));
        priorX = dx;
        priorY = dy;
        if (!m.grounded) {
            if (m.rise > .95f)
                poses |= 1;
            if (m.apex > .95f)
                poses |= 2;
            if (m.fall > .95f)
                poses |= 4;
            if (m.brace > .8f)
                poses |= 8;
        }

        int cx = int(m.x - m.cam), cy = int(m.y - m.camY);
        assert(cx > 195 && cx < width - 195 && cy > 346 && cy < height - 20);
        actor.draw(pixels, m);
        std::vector<int> flood;
        int largest = 0, second = 0, sx = 0, sy = 0;
        for (int y = cy - 342; y < cy + 16; y++)
            for (int x = cx - 190; x < cx + 190; x++) {
                int start = y * width + x;
                if (!pixels[start])
                    continue;
                flood.clear();
                flood.push_back(start);
                pixels[start] = 0;
                for (size_t z = 0; z < flood.size(); ++z) {
                    int offset = flood[z];
                    for (int v = -1; v <= 1; v++)
                        for (int u = -1; u <= 1; u++) {
                            int n = offset + u + v * width;
                            if (pixels[n]) {
                                pixels[n] = 0;
                                flood.push_back(n);
                            }
                        }
                }
                int size = flood.size();
                if (size > largest) {
                    second = largest;
                    largest = size;
                } else if (size > second) {
                    second = size;
                    sx = x;
                    sy = y;
                }
            }
        assert(largest > 10000);
        if (second > 8) {
            if (detached < 12)
                printf("frame %d detached area %d at %d %d\n", i / 2, second, (sx - cx) * m.face, sy - cy);
            detached++;
        }
    }
    printf("750 frames | %d stances, %d locked samples | drift %.5f px | disconnected (>8px) %d | camera "
           "delta %.3f | poses %d | dust %u\n",
           stances, contacts, worst, detached, accel, poses, m.emitted);
    assert(detached == 0 && accel < 3.0f && poses == 15 && contacts > 150 && worst < .001f && m.emitted > 0);
    for (auto p : m.dust)
        assert(p.life <= 0);
}
