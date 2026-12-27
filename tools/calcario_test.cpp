#include "../ldtk.h"
#include "../room.h"
#include "ruins_route.h"
#include <chrono>
#include <cstdio>

static Room scene;
static SurfaceGraph graphs[Count];
static unsigned pixels[width * height];
static unsigned light[width * 96];
static bool used[Calcario::Count];
static int checked, frames;
static std::vector<double> times;

// Independently reconstruct the exposed runs from cells, including the mixed
// Solid / Platform / Solid crossing at the bottom of the room.
static int cell(const Motion &m, int x, int y) {
    for (auto b : m.layout())
        if (b.x <= x && x < b.x + b.w && b.y <= y && y < b.y + b.h)
            return b.ledge ? 2 : 1;
    return 0;
}
static void checkRun(const Motion &m, int x, int y, int end, bool ledge) {
    const auto &stone = scene.stone;
    for (int dx = 0; dx < 3; ++dx)
        for (int dy = 0; dy < 3; ++dy) {
            Ink ink{pixels, x - 120 + dx, y - 48 + dy, Room::zoom};
            int a = ink.project(x - ink.cx), b = ink.project(end - ink.cx), top = ink.project(y - ink.cy);
            assert(b < width);
            std::fill_n(pixels, width * 96, 0xff000000u);
            std::fill_n(light, width * 96, 0xffffffffu);
            stone.surface(ink, m.layout(), x, y, end, ledge);
            ink.buf = light;
            stone.surface(ink, m.layout(), x, y, end, ledge);
            for (int j = 0; j < 96; ++j)
                for (int i = a - 48; i < b + 48; ++i) {
                    int k = j * width + i;
                    if (i < a || i >= b) {
                        assert(pixels[k] == 0xff000000u && light[k] == 0xffffffffu);
                    } else if (j == top) {
                        // White minus black recovers transmission at the foot line.
                        assert((light[k] & 255) - (pixels[k] & 255) <= 55);
                        ++checked;
                    }
                }
            if (dx || dy)
                continue;
            // Match stone over black to the source variants, including the mirrored cap.
            for (int id = 0; id < Calcario::Count; ++id) {
                const auto &p = stone.pieces[id];
                for (int k = 0; k + 10 <= p.w && !used[id]; ++k) {
                    int start = id == Calcario::Left + 1 ? p.w - k - 1 : k;
                    auto row = p.pixels + p.w * p.t;
                    for (int i = a; i + 10 <= b; ++i) {
                        int t = 0;
                        while (t < 10 && pixels[top * width + i + t] ==
                                             (0xff000000u | row[start + (id == Calcario::Left + 1 ? -t : t)]))
                            ++t;
                        if (t == 10) {
                            used[id] = true;
                            break;
                        }
                    }
                }
            }
        }
}
static void inspect(const Motion &m) {
    assert(m.site == Spring && Room::zoom == 2.f / 3);
    int count[3] = {};
    for (auto &p : scene.stone.pieces) {
        assert((p.w <= 43 && p.h == 43) || (p.w > 90 && p.w <= 171 && (p.h == 43 || p.h == 64)));
        bool clear = false, solid = false, partial = false;
        for (int i = 0; i < p.w * p.h; i++) {
            unsigned v = p.pixels[i], a = v >> 24;
            clear |= !a;
            solid |= a >= 250;
            partial |= a > 0 && a < 250;
            for (int shift : {0, 8, 16})
                assert(((v >> shift) & 255) <= a);
        }
        assert(clear && solid && partial);
    }
    for (int y = 16; y < m.mapH; y += 16) {
        auto kind = [&](int x) {
            int k = cell(m, x, y);
            return k == 1 && cell(m, x, y - 1) == 1 ? 0 : k;
        };
        for (int x = 0; x < m.mapW;) {
            int k = kind(x), from = x;
            do {
                x += 16;
            } while (x < m.mapW && kind(x) == k);
            if (k) {
                ++count[k];
                checkRun(m, from, y, x, k == 2);
            }
        }
    }
    assert(count[1] == 12 && count[2] == 9);
    for (bool seen : used)
        assert(seen);
    fprintf(stderr,
            "Nascente: %d solid tops, %d platforms, 11 variants, 9 rounding offsets, %d contact samples. "
            "Alpha and edges OK.\n",
            count[1], count[2], checked);
}
static bool movie;
static void observe(const Expedition &e) {
    if (e.ticks % 2)
        return;
    auto start = std::chrono::steady_clock::now();
    scene.explore(pixels, e.m, e.c, e.j);
    times.push_back(
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    if (movie)
        assert(fwrite(pixels, 4, width * height, stdout) == width * height);
    ++frames;
}
int main(int argc, char **) {
    movie = argc > 1;
    assert(world().load(nullptr) && scene.init("assets/motion.bin"));
    graphs[Spring].build(level(Spring));
    Expedition a(graphs, "build/cal/saves");
    inspect(a.m);
    a.observe = observe;
    for (int i = 0; i < 90; i++)
        a.tick();
    for (auto pos : std::vector<std::pair<int, int>>{{1408, 1248},
                                                     {1968, 1344},
                                                     {2544, 1504},
                                                     {2672, 1920},
                                                     {1920, 2064},
                                                     {1840, 2288},
                                                     {2112, 2512},
                                                     {1920, 2784}}) {
        a.go(pos.first, pos.second);
        for (int i = 0; i < 48; i++)
            a.tick();
        fprintf(stderr, "frame %d: feet %.1f %.1f\n", frames, a.m.x, a.m.y);
        assert(a.m.grounded && a.m.y == pos.second);
    }
    std::sort(times.begin(), times.end());
    fprintf(stderr, "1920x1080 CPU render: %d frames, p50 %.2f ms, p95 %.2f ms\n", frames, times[frames / 2],
            times[frames * 95 / 100]);
}
