#pragma once
#include "calcario.h"
#include "journey.h"
#include <string.h>

// One family per inventory row, frames contiguous in variation-major order.
// Premultiplied BGRA, except the L8 light mask. Pivots are in display pixels.
struct Nascente {
    struct Art {
        char name[32];
        int w, h, x, y, layer, count;
        unsigned *data = nullptr;
        ~Art() { free(data); }
        bool read(Data &f) {
            int v[6];
            if (!f.read(name, sizeof name) || name[31] || !f.read(v, sizeof v))
                return false;
            w = v[0];
            h = v[1];
            x = v[2];
            y = v[3];
            layer = v[4];
            count = v[5];
            if (w < 1 || w > 2500 || h < 1 || h > 1800 || x < -2500 || x > 2500 || y < -1800 || y > 1800 ||
                count < 1 || count > 16)
                return false;
            size_t n = size_t(w) * h * count * (layer == 45 ? 1 : 4);
            data = (unsigned *)malloc(n);
            return data && f.read(data, n);
        }
#ifdef NASCENTE_TEST
        mutable unsigned selected = 0;
#endif
        const unsigned *frame(int k) const {
#ifdef NASCENTE_TEST
            selected |= 1u << (k % count);
#endif
            return data + (k % count) * w * h;
        }
    };
    Art sheets[48];
    int n = 0;
    Calcario xisto;
    unsigned *walls = nullptr;
    int ww = 0, wh = 0;
    struct Run {
        int x, y, length, offset;
    };
    Run *runs = nullptr;
    int runCount = 0, wallPixels = 0;
    ~Nascente() {
        free(walls);
        free(runs);
    }
    const Art &get(const char *name) const {
        for (int i = 0; i < n; ++i)
            if (!strcmp(name, sheets[i].name))
                return sheets[i];
        abort(); // The inventory is verified at pack time.
    }
    bool load() {
        if (!xisto.load(true))
            return false;
#ifdef PS4
        Data f("/app0/assets/nascente.bin");
#else
        Data f("assets/nascente.bin");
#endif
        char magic[4];
        if (!f.read(magic, 4) || memcmp(magic, "NAS1", 4) || !f.read(&n, 4) || n < 1 || n > 48)
            return false;
        int count = 0;
        for (int i = 0; i < n; i++) {
            auto &t = sheets[i];
            if (!t.read(f))
                return false;
            count += t.count;
            // Push distant ruins into the cool air. Keep gameplay objects at full contrast.
            if (t.layer <= 21 || t.layer == 70) {
                bool brace = !strcmp(t.name, "suporte");
                int fog = t.layer == 0    ? 36
                          : t.layer == 10 ? 85
                          : t.layer == 20 ? 97
                          : t.layer == 70 ? 166
                                          : 56;
                for (int k = 0; k < t.w * t.h * t.count; k++) {
                    unsigned p = t.data[k], a = p >> 24;
                    if (!a)
                        continue;
                    unsigned tint = t.layer == 20 ? 0x505877 : 0x142037;
                    p = (p & 0xff000000) | (blend2(p, blend2(0, tint, a), fog) & 0xffffff);
                    if (t.layer == 20) {
                        int row = k / t.w;
                        // At the base of the distant shell, let the valley show through the mist.
                        int veil = clamp(34 + (row - t.h + 162) * 177 / 162, 34, 211);
                        p = blend2(p, 0, veil);
                    }
                    if (brace)
                        p = blend2(p, 0, 80);
                    t.data[k] = p;
                }
            }
        }
        return count == 113;
    }
    static unsigned over(unsigned dest, unsigned src) {
        unsigned a = src >> 24;
        if (!a)
            return dest;
        if (a == 255)
            return src;
        return 0xff000000 | ((src & 0xffffff) + (blend2(dest, 0, a) & 0xffffff));
    }
    static int px(int v) { return (2 * v + 1) / 3; }
    static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
    static void drawAt(unsigned *buf, const Art &t, int x, int y, int frame = 0) {
        int l = x < 0 ? -x : 0, r = x + t.w > width ? width - x : t.w;
        if (l >= r || y >= height || y + t.h <= 0)
            return;
        auto src = t.frame(frame);
        for (int j = y < 0 ? -y : 0; j < t.h && y + j < height; j++) {
            auto out = buf + (j + y) * width + (x + l);
            auto in = src + j * t.w + l;
            if (t.layer == 0)
                memcpy(out, in, (r - l) * 4);
            else
                for (int i = 0; i < r - l; i++)
                    out[i] = over(out[i], in[i]);
        }
    }
    void put(Ink ink, const char *name, int x, int y, int frame = 0, int dx = 0, int dy = 0) const {
        auto &t = get(name);
        drawAt(ink.buf, t, ink.project(x - ink.cx) - t.x + dx, ink.project(y - ink.cy) - t.y + dy, frame);
    }
    void sky(Ink ink) const {
        for (auto name : {"a_concha_longe", "a_concha_meio"}) {
            auto &t = get(name);
            float speed = t.layer == 0 ? .12f : .38f;
            int x = clamp(t.x + int(ink.cx * ink.zoom * speed + .5f), 0, t.w - width);
            int y = clamp(t.y + int(ink.cy * ink.zoom * speed + .5f), 0, t.h - height);
            drawAt(ink.buf, t, -x, -y);
        }
    }

    // Build the masonry once from the loaded IntGrid. The mask excludes one-way platforms.
    bool prepare(const Ruins::Level &level) {
        int cols = level.w / 16, rows = level.h / 16;
        if (walls)
            return runs != nullptr;
        ww = px(level.w);
        wh = px(level.h);
        walls = (unsigned *)calloc(size_t(ww) * wh, 4);
        if (!walls)
            return false;
        auto grid = (unsigned char *)calloc(cols * rows, 1);
        if (!grid)
            return false;
        for (int i = 0; i < level.count; ++i) {
            const auto &b = level.blocks[i];
            if (b.ledge || b.x < 0 || b.y < 0 || b.x >= level.w || b.y >= level.h)
                continue;
            for (int y = b.y / 16; y < (b.y + b.h) / 16; y++)
                memset(grid + y * cols + b.x / 16, 255, b.w / 16);
        }
        auto filled = [&](int x, int y) {
            return x < 0 || x >= cols || y < 0 || y >= rows || grid[y * cols + x] != 0;
        };
        // Distance to open air controls occlusion inside deep walls.
        for (int pass = 0; pass < 2; pass++)
            for (int k = 0; k < rows * cols; k++) {
                int i = pass ? rows * cols - 1 - k : k, d = pass ? 1 : -1;
                auto &dist = grid[i];
                if (!dist)
                    continue;
                if (i % cols + d >= 0 && i % cols + d < cols && grid[i + d] < dist)
                    dist = grid[i + d] + 1;
                if (i + d * cols >= 0 && i + d * cols < rows * cols && grid[i + d * cols] < dist)
                    dist = grid[i + d * cols] + 1;
            }
        const Art &cal = get("cal_massa"), &sal = get("sal_massa");
        // Overlap adjacent stones to avoid a hard texture boundary at the fork.
        auto stamp = [&](const Art &t, int x, int y, int id, int alpha, int maxW = 4096, int maxH = 4096) {
            auto src = t.frame(id);
            for (int j = 0; j < t.h && j < maxH && y + j < wh; j++) {
                if (y + j < 0)
                    continue;
                for (int i = 0; i < t.w && i < maxW && x + i < ww; i++) {
                    if (x + i < 0)
                        continue;
                    auto &p = walls[(y + j) * ww + x + i];
                    unsigned q = src[j * t.w + i];
                    if (t.layer == 30) {
                        int u = clamp(i, 0, 32), v = clamp(j, 0, 32);
                        int weight = (x <= 0 ? 32 : u) * (y <= 0 ? 32 : v) / 4;
                        p = blend2(p, q, weight);
                    } else if (p)
                        p = blend2(p, over(p, q), alpha);
                }
            }
        };
        for (int y = 0, j = 0; y < wh; y += cal.h - 32, j++)
            for (int x = -(j % 2) * 116, i = 0; x < ww; x += cal.w - 32, i++) {
                bool deep = y >= wh * 3 / 5 || (y >= wh * 2 / 5 && x < ww / 3);
                int v = deep ? (i + j * 2) % 3 : ((i * 3 + j * 5) % 7 < 4 ? 0 : 1 + (i + j) % 2);
                stamp(deep ? sal : cal, x, y, v, 256);
            }
        // Perimeter strips, alternating variants along each continuous run.
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < cols; ++x) {
                int l = px(x * 16), t = px(y * 16);
                if (!filled(x, y)) {
                    for (int j = t; j < px((y + 1) * 16); ++j)
                        memset(walls + j * ww + l, 0, (px((x + 1) * 16) - l) * 4);
                }
            }
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < cols; ++x) {
                if (!filled(x, y))
                    continue;
                for (int d : {-1, 1}) {
                    if (filled(x + d, y) || (y > 0 && filled(x, y - 1) && !filled(x + d, y - 1)))
                        continue;
                    int edge = px((d < 0 ? x : x + 1) * 16);
                    for (int k = y; k < rows && filled(x, k) && !filled(x + d, k); k += 23) {
                        bool deep = k * 16 >= 1856;
                        auto &s = get(deep ? (d < 0 ? "sal_lado_e" : "sal_lado_d")
                                           : (d < 0 ? "cal_lado_e" : "cal_lado_d"));
                        int stop = k + 1;
                        while (stop < rows && stop < k + 24 && filled(x, stop) && !filled(x + d, stop))
                            ++stop;
                        stamp(s, edge - s.x, px(k * 16), (x + k) % 2, 225, s.w, px(stop * 16) - px(k * 16));
                    }
                }
                if (!filled(x, y + 1) && !(x > 0 && filled(x - 1, y) && !filled(x - 1, y + 1))) {
                    for (int k = x; k < cols && filled(k, y) && !filled(k, y + 1); k += 23) {
                        auto &s = get(y * 16 >= 1760 ? "sal_teto" : "cal_teto");
                        int stop = k + 1;
                        while (stop < cols && stop < k + 24 && filled(stop, y) && !filled(stop, y + 1))
                            ++stop;
                        stamp(s, px(k * 16), px((y + 1) * 16) - s.y, (k + y) % 2, 225,
                              px(stop * 16) - px(k * 16));
                    }
                }
            }
        for (int y = 1; y < rows; ++y)
            for (int x = 1; x < cols; ++x) {
                bool q[] = {filled(x - 1, y - 1), filled(x, y - 1), filled(x, y), filled(x - 1, y)};
                int total = q[0] + q[1] + q[2] + q[3];
                if (total != 1 && total != 3)
                    continue;
                // Salt also collects on the dripping western soffit.
                bool deep = y * 16 >= 1760 || (y * 16 == 528 && x * 16 <= 624);
                auto &s =
                    get(total == 1 ? (deep ? "sal_quina" : "cal_quina") : (deep ? "sal_junta" : "cal_junta"));
                for (int i = 0; i < 4; i++)
                    if (q[i] == (total == 1))
                        stamp(s, px(x * 16) - s.x, px(y * 16) - s.y, total == 1 ? (i + 2) % 4 : i, 215);
            }
        for (int j = 0; j < wh; ++j)
            for (int i = 0; i < ww; ++i) {
                auto &p = walls[j * ww + i];
                if (!p)
                    continue;
                int x = (i * 3 + 1) / 32, y = (j * 3 + 1) / 32;
                int dist = grid[y * cols + x];
                p = blend2(p, 0xff0b0e1c, clamp(92 + dist * 9, 85, 223));
            }
        free(grid);
        // Compact nonempty rows in place. Only these intervals need copying per frame.
        for (int y = 0; y < wh; y++)
            for (int x = 0; x < ww; x++)
                if (walls[y * ww + x] && (!x || !walls[y * ww + x - 1]))
                    runCount++;
        runs = (Run *)malloc(runCount * sizeof(Run));
        if (!runs)
            return false;
        int run = 0;
        for (int y = 0; y < wh; y++)
            for (int x = 0; x < ww;) {
                if (!walls[y * ww + x]) {
                    ++x;
                    continue;
                }
                int a = x;
                while (x < ww && walls[y * ww + x])
                    ++x;
                runs[run++] = {a, y, x - a, wallPixels};
                memmove(walls + wallPixels, walls + y * ww + a, (x - a) * 4);
                wallPixels += x - a;
            }
        auto compact = (unsigned *)realloc(walls, wallPixels * 4);
        if (compact)
            walls = compact;
        for (int i = 0; i < n; i++)
            if (sheets[i].layer == 30 || sheets[i].layer == 32) {
                free(sheets[i].data);
                sheets[i].data = nullptr;
            }
        return true;
    }
    void masonry(Ink ink) const {
        int x = ink.project(ink.cx), y = ink.project(ink.cy);
        for (int i = 0; i < runCount; i++) {
            auto &r = runs[i];
            int j = r.y - y;
            if (j < 0)
                continue;
            if (j >= height)
                break;
            int l = r.x - x < 0 ? x - r.x : 0;
            int stop = clamp(width + x - r.x, 0, r.length);
            if (l < stop)
                memcpy(ink.buf + j * width + (r.x - x + l), walls + r.offset + l, (stop - l) * 4);
        }
    }
    void surfaces(Ink ink, const Motion &m, const Calcario &stone) const {
        for (auto b : m.layout()) {
            if (b.x < 0 || b.x >= m.mapW || b.y <= 0 || b.y >= m.mapH)
                continue;
            const auto &rock = b.y >= 1856 ? xisto : stone;
            int end = b.x + b.w, start = -1;
            for (int x = b.x; x <= end; x += 16) {
                bool top = x < end;
                if (top && !b.ledge)
                    for (auto prev : m.layout())
                        if (!prev.ledge && prev.y + prev.h == b.y && x >= prev.x && x < prev.x + prev.w) {
                            top = false;
                            break;
                        }
                if (top && start < 0)
                    start = x;
                if (!top && start >= 0) {
                    rock.surface(ink, m.layout(), start, b.y, x, b.ledge);
                    start = -1;
                }
            }
        }
    }
    void glow(Ink ink, int x, int y, int strength) const {
        auto &t = get("luz_banco");
        int l = ink.project(x - ink.cx) - t.x, top = ink.project(y - ink.cy) - t.y;
        auto mask = (const unsigned char *)t.frame(0);
        for (int j = top < 0 ? -top : 0; j < t.h && j + top < height; j++) {
            for (int i = l < 0 ? -l : 0; i < t.w && l + i < width; i++) {
                auto &p = ink.buf[(j + top) * width + l + i];
                int a = mask[j * t.w + i] * strength / 256;
                p = blend2(p, 0xff80f7e1, a);
            }
        }
    }
    void draw(Ink ink, const Motion &m, const Calcario &stone, int rest) {
        using namespace Ruins;
        auto &levelA = level(Spring);
        if (!walls && !prepare(levelA))
            return;
        int tick = int(m.time * 12.f + .0001f);
        sky(ink);
        auto point = [&](Feature f, const char *name, int frame = 0, int dx = 0, int dy = 0, int id = 0) {
            if (auto p = levelA.find(f, id))
                put(ink, name, p->x, p->y, frame, dx, dy);
        };
        // Layers 20–25. Keep the deck and the brass control on their LDtk anchors.
        point(Hint, "a_concha");
        point(Balcony, "reservatorio");
        point(Exit, "dreno", 0, 0, 0, 2);
        point(Exit, "dreno", 1, 0, 0, 2);
        point(Dock, "cais", m.flags & Ferry ? 0 : 1);
        int k = 0;
        for (auto b : m.layout())
            if (b.ledge) {
                if (k == 1 || k == 2 || k == 3) {
                    int v = k - 1;
                    constexpr int ledgeOffset[] = {280, 261, 302};
                    put(ink, "suporte", b.x + b.w / 2 + (k == 3 ? -30 : 0), b.y, v, 0, ledgeOffset[v]);
                }
                ++k;
            }
        point(Hint, "a_concha_gesto", tick);
        point(Exit, "vao_01", 0, 0, 0, 1);
        point(Exit, "vao_02", 0, 0, 0, 2);
        masonry(ink);
        // Hangers attach to the soffit, with the inventory pivot at the hanging end.
        const int cords[][2] = {{136, 736}, {659, 416}, {2200, 208}, {3088, 736}};
        const int salt[][2] = {{2272, 2784}, {3040, 2144}, {3376, 1920}, {2672, 2352}};
        for (int i = 0; i < 4; i++) {
            put(ink, "cordame", cords[i][0], cords[i][1] + 410, i);
            put(ink, "concrecao", salt[i][0], salt[i][1], i, 0, 7);
        }
        put(ink, "musgo", 166, 1488, 0);
        put(ink, "musgo", 1440, 1274, 1);
        put(ink, "musgo", 3056, 1692, 2);
        const int drops[][2] = {{204, 736}, {510, 528}, {2130, 144}, {3180, 736}, {3296, 1808}};
        for (int i = 0; i < 5; i++)
            put(ink, "gotas", drops[i][0], drops[i][1] + 160, 8 * (i % 2) + (tick + i * 3) % 8);
        surfaces(ink, m, stone);
        auto seat = levelA.find(Seat);
        if (seat)
            glow(ink, seat->x, seat->y, rest ? 170 : 89 + int(14 * sinf(2 * m.time)));
        point(Seat, "banco_a");
        if (seat)
            glow(ink, seat->x, seat->y - 118, rest ? int(118 * sinf(pi * rest / 96.f)) : 12);
        if (rest && seat) {
            point(Seat, "pulso_banco", clamp((96 - rest) / 10, 0, 9));
        }
        bool active = m.flags & Ferry, lift = m.flags & Victory;
        // Registration compensates for unequal transparent margins between states.
        point(Dock, active ? "balsa_ativa" : "balsa_travada", 0, active ? 6 : -6);
        point(Lift, lift ? "guincho_ativo" : "guincho_travado", 0, lift ? 5 : -5);
        point(Balcony, "retorno");
        if (!(m.flags & Plume))
            point(Crest, "pluma", tick);
    }
    void foreground(Ink ink) const {
        put(ink, "a_recorte", 4, 1384, 0);
        put(ink, "a_recorte", 3836, 1136, 1);
    }
};
