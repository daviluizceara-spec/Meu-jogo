#include "../ldtk.h"
#include "../room.h"
#include "../sound.h"
#include "ruins_route.h"
#include <chrono>
#include <cstdio>

static Room scene;
static Sound sound;
static unsigned pixels[width * height];
static SurfaceGraph graphs[Count];
static FILE *pcm;
static int track;
static std::vector<double> times[Count];
// Continuous sections of two sessions. No simulation steps skipped between shots.
static int reel(int frame) {
    const int spans[][3] = {{0, 460, 680},     {0, 2795, 2990},   {0, 3450, 3640},   {0, 5255, 5390},
                            {0, 5645, 5790},   {0, 6850, 7020},   {0, 11435, 11595}, {0, 14810, 14945},
                            {0, 16030, 16170}, {0, 16730, 16870}, {0, 17750, 17930}, {0, 19090, 19215},
                            {0, 19215, 19490}, {0, 20675, 20810}, {0, 20855, 21060}};
    for (auto &s : spans)
        if (track == s[0] && frame >= s[1] && frame < s[2])
            return std::min(frame - s[1], s[2] - 1 - frame);
    return -1;
}
static void observe(const Expedition &e) {
    if (e.ticks % 2)
        return;
    const auto &m = e.m;
    const auto &c = e.c;
    int f = e.ticks / 2;
    int left = reel(f);
    if (pcm) {
        sound.environment(m.site, c.lab.volume);
        sound.trigger(c.sounds, c.lab.volume);
        int16_t samples[1600];
        sound.mixFrames(samples, 800);
        if (left < 0)
            return;
        if (left < 6)
            for (auto &v : samples)
                v = int16_t(v * (left / 6.f));
        assert(fwrite(samples, 2, 1600, pcm) == 1600);
    } else if (f % 12 || e.j.fade)
        return;
    auto start = std::chrono::steady_clock::now();
    scene.explore(pixels, m, c, e.j);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    times[m.site].push_back(ms);
    if (pcm) {
        if (left < 6)
            for (auto &pixel : pixels)
                pixel = blend2(pixel, 0xff101722, 256 - 42 * left);
        assert(fwrite(pixels, 4, width * height, stdout) == width * height);
    }
}
int main(int argc, char **) {
    assert(world().load(nullptr) && scene.init("assets/motion.bin") && sound.load());
    for (int i = 0; i < Count; i++)
        graphs[i].build(level(i));
    if (argc > 1) {
        pcm = fopen("build/ruins.pcm", "wb");
        assert(pcm);
    }
    Expedition a(graphs, "build/film-save/a");
    a.observe = observe;
    collect(a);
    ++track;
    Expedition b(graphs, "build/film-save/b");
    b.observe = observe;
    b.cross(2);
    b.cross(6);
    b.cross(8);
    b.choir();
    b.cross(9);
    b.use(Seat);
    b.cross(12);
    b.boss();
    if (pcm)
        fclose(pcm);
    for (int i = 0; i < Count; i++) {
        auto &v = times[i];
        if (v.empty())
            continue;
        std::sort(v.begin(), v.end());
        fprintf(stderr, "%s n=%zu p50=%.2f ms p95=%.2f ms max=%.2f ms\n", level(i).name, v.size(),
                v[v.size() / 2], v[v.size() * 95 / 100], v.back());
    }
}
