#define NASCENTE_TEST
#include "../sound.h"
#include "../ldtk.h"
#include "../room.h"
#include "ruins_route.h"
#include <chrono>
#include <cstdio>

static Room scene;
static SurfaceGraph graphs[Count];
static unsigned pixels[width * height];
static unsigned light[width * 96];
static bool variants[2][Calcario::Count];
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
static int deckPixels, worst;
static void checkRun(const Motion &m, int x, int y, int end, bool ledge) {
    // Validate the actual V2 contact strip separately from the external-map fallback.
    for (int sx = Room::screen(x); sx < Room::screen(end); ++sx) {
        int first = 99;
        for (int i = 0; i < (*scene.stream.resident.spring).n; ++i) {
            auto &t = (*scene.stream.resident.spring).sheets[i];
            if (t.layer != 40 || sx < t.x || sx >= t.x+t.w)
                continue;
            for (int dy = 0; dy <= 5; ++dy) {
                int sy = Room::screen(y)+dy-t.y;
                if (sy >= 0 && sy < t.h && (t.data[sy*t.w+sx-t.x] >> 24) >= 128)
                    first = std::min(first,dy);
            }
        }
        assert(first <= 5);
        worst = std::max(first,worst);
        ++deckPixels;
    }
    // Regression coverage for the limestone fallback.
    const auto &stone = y >= 1856 ? (*scene.stream.resident.spring).xisto : scene.stone;
    auto &used = variants[stone.schist];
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
                    int start = !stone.schist && id == Calcario::Left + 1 ? p.w - k - 1 : k;
                    auto row = p.pixels + p.w * p.t;
                    for (int i = a; i + 10 <= b; ++i) {
                        int t = 0;
                        while (t < 10 &&
                               pixels[top * width + i + t] ==
                                   (0xff000000u |
                                    row[start + (!stone.schist && id == Calcario::Left + 1 ? -t : t)]))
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
    for (auto set : {&scene.stone, &(*scene.stream.resident.spring).xisto})
        for (auto &p : set->pieces) {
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
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < Calcario::Count; i++)
            assert(variants[j][i]);
    fprintf(stderr,
            "Nascente: %d solid tops, %d platforms, 22 variants, 9 rounding offsets, %d contact samples. "
            "Alpha and edges OK.\n",
            count[1], count[2], checked);
}
static bool movie, audioOnly;
static Sound sound;
static FILE *pcm;
static void observe(const Expedition &e) {
    if (e.ticks % 2)
        return;
    if (!audioOnly) {
        auto start = std::chrono::steady_clock::now();
        scene.explore(pixels, e.m, e.c, e.j);
        times.push_back(
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    }
    if (movie) {
        sound.update(e.m, e.c, e.j);
        int16_t samples[1600];
        sound.mixFrames(samples, 800);
        assert(fwrite(samples, 2, 1600, pcm) == 1600);
        if (!audioOnly)
            assert(fwrite(pixels, 4, width * height, stdout) == width * height);
    }
    ++frames;
}
int main(int argc, char **argv) {
    audioOnly = argc == 2 && !strcmp(argv[1], "--audio");
    movie = argc > 1;
    assert(world().load(nullptr) && scene.init("assets/motion.bin"));
    if (movie) {
        pcm = fopen(audioOnly ? "build/nas/spring.pcm" : "build/nas/preview.pcm", "wb");
        assert(pcm && sound.load());
    }
    assert(scene.stream.prime(Spring));
    auto &spring = (*scene.stream.resident.spring);
    int bytes = spring.wallPixels * 4 + spring.runCount * sizeof(Nascente::Run);
    for (int i = 0; i < spring.n; i++) {
        auto &t = spring.sheets[i];
        if (t.data)
            bytes += t.w * t.h * t.count * (t.layer == 45 ? 1 : 4);
    }
    for (auto set : {&scene.stone, &spring.xisto})
        for (auto &p : set->pieces)
            bytes += 4 * p.w * p.h;
    fprintf(stderr, "Scene textures and wall runs: %d bytes\n", bytes);
    assert(bytes < 48 * 1024 * 1024);
    graphs[Spring].build(level(Spring));
    const char *dir = "build/nas/saves";
    remove("build/nas/saves/mundo-0.sav");
    remove("build/nas/saves/mundo-1.sav");
    Expedition a(graphs, dir);
    assert(spring.originalGrid);
    inspect(a.m);
    fprintf(stderr,"V2: %d projected deck columns covered, max gap %d px.\n",deckPixels,worst);
    // The compacted rows must cover every projected Solid cell, including
    // internal corners, without a single pixel spilling onto a Platform.
    std::vector<bool> mask(spring.ww * spring.wh);
    for (int i = 0; i < spring.runCount; i++) {
        auto r = spring.runs[i];
        assert(r.x >= 0 && r.x + r.length <= spring.ww && r.y >= 0 && r.y < spring.wh);
        for (int j = 0; j < r.length; j++)
            mask[r.y * spring.ww + r.x + j] = true;
    }
    for (int y = 0; y < a.m.mapH; y += 16)
        for (int x = 0; x < a.m.mapW; x += 16) {
            bool solid = cell(a.m, x, y) == 1;
            for (int j = Room::screen(y); j < Room::screen(y + 16); j++)
                for (int i = Room::screen(x); i < Room::screen(x + 16); i++)
                    assert(mask[j * spring.ww + i] == solid);
        }
    for (int x : {-20, 0, 480, 960, 980})
        for (int y : {-20, 0, 630, 1260, 1280}) {
            std::fill_n(pixels, width * height, 0u);
            // Exercise the retained standalone spring renderer as well as the regional pass.
            spring.draw({pixels, x, y, Room::zoom}, a.m, scene.stone, 0);
            for (unsigned p : pixels)
                assert((p >> 24) == 255);
        }
    fprintf(stderr, "Wall mask %d x %d exact. 25 camera positions covered, including shake.\n", spring.ww,
            spring.wh);
    a.observe = observe;
    for (int i = 0; i < 90; i++)
        a.tick();
    a.use(Seat);
    assert(!a.j.failed && a.j.journal.current.revision);
    a.use(Dock);
    assert(a.m.site == Spring && !a.j.flags);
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
    // Reenter using a separate post-victory save to exercise both active mechanisms.
    assert(a.j.journal.commit(Spring, Ferry | Victory));
    Expedition b(graphs, dir);
    assert(b.m.flags == (Ferry | Victory));
    b.observe = observe;
    b.use(Lift);
    assert(b.m.y == level(Spring).find(Balcony)->y);
    b.use(Crest);
    assert(b.m.flags & Plume);
    b.use(Balcony);
    assert(b.m.y == level(Spring).find(Lift)->y);
    for (int i = 0; i < 80; i++)
        b.tick();
    if (pcm)
        fclose(pcm);
    Expedition reloaded(graphs, dir);
    assert(reloaded.m.flags == (Ferry | Victory | Plume));
    if (audioOnly) {
        fprintf(stderr, "Audio: %d video frames, %d stereo sample frames.\n", frames, frames * 800);
        return 0;
    }
    for (int i = 0; i < spring.n; i++) {
        auto &t = spring.sheets[i];
        if(t.data) assert(t.selected == (1u << t.count) - 1);
    }
    fprintf(
        stderr,
        "NAS2 layers selected. Seat, locked ferry, active lift, crest, return and reloaded flags OK.\n");
    std::sort(times.begin(), times.end());
    fprintf(stderr, "1920x1080 CPU render: %d frames, p50 %.2f ms, p95 %.2f ms\n", frames, times[frames / 2],
            times[frames * 95 / 100]);
}
