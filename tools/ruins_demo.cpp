#include "../room.h"
#include "../sound.h"
#include "ruins_route.h"
#include <ctime>
#include <algorithm>
#include <vector>
unsigned pixels[width * height];
// Keep continuous sections of one playthrough. All discarded frames still run both simulation and mixing.
static int reel(int frame) {
    const int spans[][2] = {{0, 246},     {385, 565},   {649, 955},   {1090, 1548}, {1640, 2026},
                            {2304, 2494}, {3510, 3790}, {3912, 4235}, {4290, 4476}, {4665, 4840},
                            {5120, 5398}, {5540, 5890}, {6050, 6574}, {7088, 7290}, {7890, 8208}};
    for (auto &s : spans)
        if (frame >= s[0] && frame < s[1])
            return std::min(frame - s[0], s[1] - frame);
    return -1;
}
int main(int argc, char **argv) {
    bool video = argc > 1;
    Room r;
    assert(r.init("assets/motion.bin"));
    Journey j;
    Motion m;
    Combat c;
    Expedition route;
    Sound sound;
    assert(sound.load());
    j.begin(c, m, "build/film-save");
    FILE *pcm = video ? fopen("build/ruins.pcm", "wb") : nullptr;
    assert(!video || pcm);
    int roomBefore = -1, count = 0, frames = 0;
    std::vector<double> costs[10];
    for (int k = 0; k < 8208; k++) {
        Cut cut = Cut::None;
        bool use = false;
        Input cmd = route.read(j, m, c, cut, use);
        int duration = reel(k);
        bool draw = video ? duration >= 0 : k % 12 == 0;
        int before = j.flags;
        for (int s = 0; s < 2; s++) {
            j.step(c, m, cmd, s ? Cut::None : cut, use && !s);
            cmd.tap = cmd.dash = false;
            sound.environment(m.site, c.lab.volume);
            sound.trigger(c.sounds, c.lab.volume);
            c.sounds = 0;
            int16_t samples[800];
            sound.mixFrames(samples, 400);
            if (pcm && draw) {
                if (duration < 4)
                    for (auto &v : samples)
                        v = int16_t(v * duration * .25f);
                assert(fwrite(samples, 2, 800, pcm) == 800);
            }
        }
        assert(!j.failed);
        if (roomBefore != m.site || use || before != j.flags)
            fprintf(stderr, "frame %d site %d x%.0f y%.0f hp%d input%d flags%d\n", k, m.site, m.x, m.y,
                    c.life.hp, int(use), j.flags);
        if (!draw)
            continue;
        const auto start = std::clock();
        r.explore(pixels, m, c, j);
        assert(!r.ruins.failed);

        double ms = 1000. * (std::clock() - start) / CLOCKS_PER_SEC;
        if (roomBefore == m.site) {
            if (j.fade < Journey::span - 6)
                costs[m.site].push_back(ms);
        } else {
            fprintf(stderr, "site %d first draw %.2f ms\n", m.site, ms);
            roomBefore = m.site;
        }
        if (video) {
            if (duration < 8) {
                unsigned opacity = int(256 * Motion::ease((8 - duration) * .125f));
                for (auto &pixel : pixels)
                    pixel = blend2(pixel, 0xff090917, opacity);
            }
            assert(fwrite(pixels, 4, width * height, stdout) == width * height);
        }
        ++frames;
        count |= 1 << m.site;
    }
    if (pcm)
        fclose(pcm);
    assert(count == 1023 && c.boss.state == Guardian::Gone && j.flags == 63);
    fprintf(stderr, "All ten rooms, two seals, six feathers, pair and Guardian cleared. %d frames.\n",
            frames);
    for (int id = 0; id < 10; id++) {
        auto &v = costs[id];
        std::sort(v.begin(), v.end());
        double total = 0;
        for (auto t : v)
            total += t;
        fprintf(stderr, "site %d CPU Room::draw + HUD n=%zu mean %.2f ms p95 %.2f ms\n", id, v.size(),
                total / v.size(), v[v.size() * 95 / 100]);
    }
}
