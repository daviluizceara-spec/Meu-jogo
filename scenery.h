#pragma once
#include "journey.h"
#include "ink.h"

struct Scenery {
    // Standard LZ4 block. Both lengths come from bounded buffers, never from a save file.
    static bool unpack(const unsigned char *src, size_t n, unsigned char *dst, size_t size) {
        auto end = src + n;
        auto start = dst, limitOut = dst + size;
        auto length = [&](int v) {
            size_t len = v;
            if (v == 15) {
                while (src < end) {
                    int extra = *src++;
                    len += extra;
                    if (extra != 255)
                        break;
                }
            }
            return len;
        };
        while (src < end) {
            int tag = *src++;
            size_t lit = length(tag >> 4);
            if (lit > size_t(end - src) || lit > size_t(limitOut - dst))
                return false;
            memcpy(dst, src, lit);
            dst += lit;
            src += lit;
            if (src == end)
                return dst == limitOut;
            if (end - src < 2)
                return false;
            unsigned offset = src[0] + (src[1] << 8);
            src += 2;
            if (!offset || offset > size_t(dst - start))
                return false;
            size_t match = 4 + length(tag & 15);
            if (match > size_t(limitOut - dst))
                return false;
            // Repeated matches may reference bytes produced within this run.
            auto ref = dst - offset;
            while (match > offset) {
                memcpy(dst, ref, offset);
                dst += offset;
                match -= offset;
                offset *= 2;
            }
            memcpy(dst, ref, match);
            dst += match;
        }
        return false;
    }
    struct Plate {
        int w, h;
        unsigned *data = nullptr;
        void draw(unsigned *fb, int X, int Y, bool opaque) {
            int x = int(limit(X, 0, w - width)), y = int(limit(Y, 0, h - height));
            for (int row = 0; row < height; ++row) {
                auto src = data + (row + y) * w + x, dst = fb + row * width;
                if (opaque) {
                    memcpy(dst, src, width * 4);
                    continue;
                }
                for (int j = 0; j < width; j += 4) {
                    if (!(src[j] | src[j + 1] | src[j + 2] | src[j + 3]))
                        continue;
                    if ((src[j] & src[j + 1] & src[j + 2] & src[j + 3]) >= 0xff000000u) {
                        memcpy(dst + j, src + j, 16);
                        continue;
                    }
                    for (int l = j; l < j + 4; l++) {
                        unsigned c = src[l];
                        if (c)
                            dst[l] = 0xff000000u | ((c & 0xffffff) + (blend2(dst[l], 0, c >> 24) & 0xffffff));
                    }
                }
            }
        }
    } layers[3] = {{2208, 1152}, {2688, 1248}, {3360, 1400}};
    int resident = -1, ready = 0;
    bool failed = false;
    void release() {
        for (auto &p : layers) {
            free(p.data);
            p.data = nullptr;
        }
        resident = -1;
        ready = 0;
        failed = false;
    }
    ~Scenery() { release(); }
    bool load(int id, int budget = 3) {
        if (id == resident && (failed || ready == 3))
            return !failed;
        if (id != resident)
            ready = 0;
        if (id < 0 || id >= Ruins::Shrine)
            return false;
        resident = id;
        failed = true;
#ifdef PS4
        Data file("/app0/assets/ruins.bin");
#else
        Data file("assets/ruins.bin");
#endif
        unsigned index[28];
        if (!file.read(index, sizeof index) || index[id * 3 + ready] < sizeof index ||
            !file.skip(index[id * 3 + ready] - sizeof index))
            return false;
        for (; ready < 3 && budget > 0; ++ready, --budget) {
            int j = ready;
            auto &p = layers[j];
            unsigned blocks = index[id * 3 + j + 1] - index[id * 3 + j];
            if (!blocks || blocks > 16 * 1024 * 1024)
                return false;
            auto packed = (unsigned char *)malloc(blocks);
            size_t bytes = p.w * p.h * 4;
            if (!p.data)
                p.data = (unsigned *)malloc(bytes);
            bool ok = packed && p.data && file.read(packed, blocks) &&
                      unpack(packed, blocks, (unsigned char *)p.data, bytes);
            free(packed);
            if (!ok)
                return false;
        }
        failed = false;
        return true;
    }
    void draw(Ink i, const Motion &m) {
        using namespace Ruins;
        if (!load(m.site)) {
            memset(i.buf, 0, width * height * 4);
            i.zoom = 1;
            i.text(670, 490, "FALHA AO LER CENARIO", 0xffffff);
            return;
        }
        float x = (i.cx + 180) * i.zoom, y = (i.cy + 735) * i.zoom, t = m.time;
        layers[0].draw(i.buf, int(.192f * x), int(.201f * y), true);
        layers[1].draw(i.buf, int(.533f * x), int(.536f * y), false);
        Ink air{i.buf, 0, 0, 1};
        bool wet = m.site == Canal || m.site == Spring;
        unsigned light = m.site == Garden ? 0xffbdb0 : wet ? 0xb1ffed : 0xffdf96;
        if (m.site == Steps) {
            int X = 940 - int(x * .533f), Y = 729 - int(y * .536f);
            float a = .14f * t + .34f + .015f * sinf(t * 8);
            int dx = int(300 * sinf(a)), dy = -int(300 * cosf(a));
            air.line(X - dx / 4, Y - dy / 4, X + dx, Y + dy, 0x241627, 254, 7);
            air.line(X, Y, X + dx, Y + dy, 0xeaae64, 220, 2);
            air.diamond(X + dx, Y + dy, 10, 18, 0xffe5aa);
            air.disc(X, Y, 27, 0x1b1025);
            air.disc(X, Y, 21, 0xe1a661, 240, 2);
            air.diamond(X, Y, 7, 16, 0xffdd8e);
        }
        if (wet) {
            for (int k = 0; k < 72; k++) {
                int base = m.site == Canal ? 104 + (k % 6) * 492 : 1807;
                int X = base + (k * 43) % 137 - 68 - int(x * .533f);
                int Y = 181 + int(fmodf(t * (267 + 37 * (k % 5)) + k * 43, 695)) - int(y * .536f);
                air.diamond(X, Y, 1 + k % 2, 14 + k % 23, light, 56);
            }
            for (int j = 0; j < 90; j++) {
                int X = (j * 193 + 21) % 2688 - int(x * .533f);
                int Y = 920 + (j * 73) % 167 - int(y * .536f);
                int l = 6 + int(23 * (1 + sinf(j * 1.4f + t * 2)));
                air.diamond(X + int(14 * sinf(j + t)), Y, l, 2, light, 78);
            }
        }
        for (int j = 0; j < 118; j++) {
            int X = (j * 233 + 79) % 2630 - int(.49f * x) + int(38 * sinf(t * .53f + j));
            int Y = int(fmodf(j * 211.f + t * (7 + j % 23), 1320)) - int(.53f * y);
            if (!wet && m.site != Garden)
                Y = 1030 - Y;
            int a = int(114 + 93 * sinf(t * 1.6f + j));
            air.diamond(X, Y, j % 3 + 1, j % 6 + 2, light, a);
            if (j % 7 == 0)
                air.disc(X, Y, 7, light, a / 9);
        }
        layers[2].draw(i.buf, int(x + .5f), int(y + .5f), false);
        for (auto &d : doors)
            if (d.site == m.site) {
                int X = d.x - i.cx, Y = d.y - i.cy;
                if (X < -310 || X > 3190)
                    continue;
                bool sealed =
                    (d.kind == Seal && !(m.flags & key(m.site))) || (d.kind == Throne && (m.flags & Victory));
                if (sealed) {
                    for (int s = -1; s <= 1; s += 2) {
                        i.line(X - 135, Y - 235 + s * 94, X + 135, Y - 235 - s * 94, 0x1b1326, 255, 7);
                        for (int k = -5; k <= 5; k++)
                            i.diamond(X + k * 24, Y - 235 - k * s * 17, 16, 9, 0xb58354, 240);
                    }
                }
                if (d.kind == Relic && (m.flags & Feather))
                    continue;
                if (d.kind == Exit && m.site == Choir && d.x && !(m.flags & Chorus)) {
                    for (int k = -2; k <= 2; k++) {
                        int a = int(86 + 39 * sinf(4 * t + .7f * k));
                        i.diamond(X - 43 + k * 16, Y - 413, 33, 670, 0xff8451, a);
                    }
                    for (int s = -1; s <= 1; s += 2)
                        i.line(X - 198, Y - 338 + s * 145, X + 36, Y - 338 - s * 145, 0xfac98b, 219, 4);
                    continue;
                }
                if (d.kind == Exit && !d.x)
                    continue;
                int A = int(203 + 48 * cosf(t * 3 + d.x));
                int v = d.kind == Exit     ? 122
                        : d.kind == Throne ? 628
                        : d.kind == Seat   ? 210
                        : d.kind == Arch   ? 489
                                           : 235;
                int h = Y - v + int(sinf(d.x + t * 2) * 10);
                if (d.kind == Exit) {
                    for (int k = 0; k < 3; ++k)
                        i.diamond(X - 172 + k * 37, h, 6, 9, light, 100 + k * 43);
                    continue;
                }
                unsigned tint = sealed            ? 0xff8e47
                                : d.kind == Relic ? 0xff5149
                                : d.kind == Seat  ? 0x54ffe0
                                                  : light;
                int r = d.kind == Hidden && !(m.flags & Discovered) ? 44 : 106;
                for (int k = 6; k > 0; --k)
                    i.disc(X, h, r * k / 6, tint, (A - 65) / 6);
                i.diamond(X, h, r / 5, r / 2, tint, A);
                i.diamond(X, h, r / 13, r / 3, 0xfff8cd, A);
                if (d.kind == Seat || d.kind == Font || d.kind == Relic) {
                    for (int j = 0; j < 17; j++) {
                        float q = fmodf(j * .366f + t * .39f, 1.f);
                        int a = int(225 * sinf(pi * q));
                        i.diamond(X + int(76 * sinf(t + j * 11)), Y - 138 - int(q * 232), 3, 9, tint, a);
                    }
                }
            }
    }
    static void overlay(unsigned *dst, const Motion &m, const Combat &c, const Journey &j) {
        using namespace Ruins;
        if (m.site < 0)
            return;
        Ink ui{dst, 0, 0, 1};
        const char *msg = nullptr;
        auto d = j.near(m);
        if (!c.lab.open && c.life.alive()) {
            if (m.site == Choir && m.x > 4250 && !(m.flags & Chorus))
                msg = "DERROTE A DUPLA";
            else if (j.notice)
                msg = j.failed ? "FALHA AO SALVAR" : "SALVO";
            else if (m.sanctum && c.boss.state == Guardian::Gone)
                msg = "VOLTAR";
            else if (d && !m.sanctum) {
                if (d->kind == Seal && !(m.flags & key(m.site)))
                    msg = (m.site == Vigil || m.site == Garden) ? "DESTRANCAR" : "FECHADO";
                else if (d->kind == Throne && (m.flags & Victory))
                    msg = "SILENCIO";
                else if (d->kind == Seat)
                    msg = "DESCANSAR";
                else if (d->kind == Relic)
                    msg = "RECOLHER";
                else if (d->kind == Font)
                    msg = "LUME";
                else if (d->kind == Hidden && !(m.flags & Discovered))
                    msg = "INVESTIGAR";
                else
                    msg = "ENTRAR";
            }
        }
        if (msg && !j.fade) {
            char str[64];
#ifdef PS4
            const char *prefix = "CIMA  ";
#else
            const char *prefix = "E  ";
#endif
            snprintf(str, sizeof str, "%s%s",
                     j.notice || !strcmp(msg, "DERROTE A DUPLA") || !strcmp(msg, "FECHADO") ||
                             !strcmp(msg, "SILENCIO")
                         ? ""
                         : prefix,
                     msg);
            int half = int(strlen(str)) * 9;
            for (int v = -26; v <= 26; v++)
                ui.line(906 - half + abs(v), 958 + v, 1014 + half - abs(v), 958 + v, 0x090918, 226);
            for (int s = -1; s <= 1; s += 2)
                ui.diamond(960 + s * (half + 33), 958, 5, 10, 0xe8b27b);
            ui.text(960 - half, 948, str, 0xffe7bd);
        }
        if (j.fade) {
            int a = int(256 * Motion::ease(float(j.fade) / (j.span - 6)));
            for (int k = 0; k < width * height; k++)
                dst[k] = blend2(dst[k], 0xff080814, a);
        }
    }
};
