#pragma once
#include "journey.h"
#include "ink.h"

struct Scenery {
    static void rect(unsigned *dst, int x, int y, int w, int h, unsigned c) {
        int end = x + w < width ? x + w : width, base = y + h < height ? y + h : height;
        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;
        if (x >= end)
            return;
        for (; y < base; ++y) {
            auto row = dst + y * width;
            for (int i = x; i < end; i++)
                row[i] = 0xff000000 | c;
        }
    }
    static void draw(Ink ink, const Motion &m) {
        using namespace Ruins;
        unsigned *fb = ink.buf;
        const unsigned palettes[] = {0x446677, 0x595576, 0x496175, 0x36475f, 0x715965,
                                     0x316571, 0x446956, 0x714956, 0x645976, 0x54455f};
        unsigned tint = palettes[m.site] | 0xff000000;
        int cx = ink.cx, cy = ink.cy;
        for (int y = 0; y < height; y++) {
            int k = abs(y - height / 2);
            unsigned c = blend2(0xff172130, tint, 225 - k / 4);
            rect(fb, 0, y, width, 1, c);
        }
        // Reference grid stays in world space, behind the walkable edges.
        unsigned grid = blend2(0xff182230, tint, 122);
        for (int x = (cx / 240) * 240; x < cx + 2880; x += 240)
            rect(fb, ink.project(x - cx), 0, 1, height, grid);
        for (int y = (cy / 240) * 240; y < cy + 1620; y += 240)
            rect(fb, 0, ink.project(y - cy), width, 1, grid);
        auto box = [&](int x, int y, int w, int h, unsigned c) {
            int u = ink.project(x), v = ink.project(y);
            rect(fb, u, v, ink.project(x + w) - u, ink.project(y + h) - v, c);
        };
        for (auto b : m.layout()) {
            int x = b.x - cx, y = b.y - cy;
            if (x + b.w < 0 || x >= 2880 || y + b.h < 0 || y >= 1620)
                continue;
            if (b.ledge) {
                box(x, y, b.w, b.h, 0x594f50);
                box(x, y, b.w, 6, 0xffcf82);
                for (int k = 15; k < b.w - 5; k += 45)
                    box(x + k, y + 8, 10, 4, 0xc6a676);
                continue;
            }
            box(x, y, b.w, b.h, 0x152232);
            // Do not draw a walkable lip inside a merged mass.
            int end = b.x + b.w, from = b.x;
            while (from < end) {
                int until = end, next = from;
                for (auto prev : m.layout())
                    if (!prev.ledge && prev.y + prev.h == b.y) {
                        if (prev.x <= from && prev.x + prev.w > next)
                            next = prev.x + prev.w;
                        if (prev.x > from && prev.x < until)
                            until = prev.x;
                    }
                if (next > from) {
                    from = next;
                    continue;
                }
                box(from - cx, y, until - from, 7, 0xb4d4d9);
                box(from - cx, y + 7, until - from, 8, 0x416577);
                from = until;
            }
        }
        if (m.sanctum)
            return;
        auto &l = level(m.site);
        for (int k = 0; k < l.n; k++) {
            auto &p = l.points[k];
            int x = p.x - cx, y = p.y - cy;
            if (x < -240 || x > 3120 || y < 0 || y > 2220)
                continue;
            unsigned col = 0x77f3d4;
            if (p.kind == Exit) {
                if (p.target < 0)
                    continue;
                if (p.hidden && !(m.flags & Discovered)) {
                    for (int a = 0; a < 3; a++)
                        ink.diamond(x - 44 + int(19 * sin(m.time * 3 + a)), y - 100 - 40 * a, 4, 9, 0xf8c6ff);
                    continue;
                }
                if (!p.open(m.flags))
                    col = 0xff9669;
                int dir = p.side == Right ? 1 : p.side == Left ? -1 : 0;
                int vert = p.side == Top ? -1 : p.side == Bottom ? 1 : 0;
                if (dir) {
                    box(x - dir * 35 - 5, y - p.h, 10, p.h, col);
                    for (int j = 0; j < 3; j++)
                        box(x - dir * 35 - 13, y - p.h + 14 + j * 20, 26, 6, 0x152232);
                } else {
                    box(x - 135, y - 8, 270, 8, col);
                    if (vert == -1)
                        for (int a = 45; a < 430; a += 36) {
                            box(x - 135, y - a, 3, 16, col);
                            box(x + 132, y - a, 3, 16, col);
                        }
                }
                int Y = y - 180 + int(8 * sinf(m.time * 3));
                for (int a = -1; a <= 1; a += 2) {
                    if (p.open(m.flags))
                        ink.line(x + dir * 26, Y + vert * 26, x - dir * 9 + a * vert * 36,
                                 Y - vert * 9 + a * dir * 36, col, 252, 4);
                    else
                        ink.line(x - 26, Y - a * 26, x + 26, Y + a * 26, col, 255, 4);
                }
                continue;
            }
            if ((p.kind == Lever || p.kind == Objective) && (m.flags & p.lock))
                continue;
            if ((p.kind == Throne && (m.flags & Victory)) || (p.kind == Relic && (m.flags & Feather)))
                continue;
            if (p.kind == Hint) {
                // Survey marks identify landmarks without introducing story text.
                if (m.site == Spring || m.site == Bell || m.site == Steps) {
                    int side = m.site == Steps && p.x < 600 ? -1 : 1;
                    int dir = m.site == Spring || (m.site == Steps && p.x < 600) ? 1 : -1;
                    int u = x - side * 16, v = y - 160;
                    for (int d = -1; d <= 1; d += 2) {
                        ink.line(u + side * 44, v, u + side * 17, v + d * 22, 0xeac692, 213, 3);
                        ink.line(u, v + dir * 44, u + d * 22, v + dir * 17, 0xa1eae3, 213, 3);
                    }
                }
                continue;
            }
            if (p.kind == Seat) {
                box(x - 86, y - 73, 172, 16, col);
                box(x - 63, y - 57, 18, 57, 0x243745);
                box(x + 45, y - 57, 18, 57, 0x243745);
                ink.disc(x, y - 125, 25, col, 220, 4);
            } else if (p.kind == Lever || p.kind == Objective || p.kind == Throne) {
                col = p.kind == Throne ? 0xff8860 : 0xffcd7d;
                box(x - 50, y - 18, 100, 18, col);
                if (p.kind == Lever) {
                    ink.line(x, y - 12, x + 48, y - 103, col, 256, 6);
                    ink.disc(x + 48, y - 103, 16, col);
                } else {
                    int tall = p.kind == Throne ? 310 : 182;
                    box(x - 11, y - tall, 22, tall, 0x2a2634);
                    ink.diamond(x, y - tall, 53, 68, col);
                    ink.diamond(x, y - tall, 38, 50, 0x232639);
                    ink.diamond(x, y - tall, 12, 21, col);
                }
            } else if (p.kind == Relic || p.kind == Font) {
                if (p.kind == Relic)
                    col = 0xffb5ff;
                for (int a = 0; a < 3; a++)
                    ink.diamond(x, y - 65 - 51 * a + int(sin(m.time * 3) * 11), 14, 22, col, 240 - a * 38);
            }
        }
    }
    static void overlay(unsigned *dst, const Motion &m, const Combat &c, const Journey &j) {
        using namespace Ruins;
        if (m.site < 0)
            return;
        Ink ui{dst, 0, 0, 1};
        if (!m.sanctum && !c.lab.open && !j.fade) {
            auto &l = level(m.site);
            int len = int(strlen(l.name)) * 18;
            rect(dst, width - len - 126, 41, len + 86, 49, 0x122030);
            ui.text(width - len - 109, 55, l.name, 0xd7eaed);
            char letter[] = {char('A' + m.site), 0};
            ui.text(width - 76, 55, letter, 0xffcc88);
            const char *hint = nullptr;
            auto p = j.near(m);
            bool key = false;
            char travel[55] = {};
            if (!c.life.alive())
                hint = nullptr;
            else if (j.notice && j.failed)
                hint = "FALHA AO SALVAR";
            else if (j.wait)
                hint = "DESCANSANDO";
            else if (p) {
                key = true;
                switch (p->kind) {
                case Seat:
                    hint = "DESCANSAR";
                    break;
                case Relic:
                    hint = "SEXTA PENA";
                    break;
                case Font:
                    hint = "REPOR LUME";
                    break;
                case Lever:
                    hint = "ABRIR ATALHO";
                    break;
                case Objective:
                    hint = "SOLTAR PRESILHA";
                    break;
                case Throne:
                    hint = "ENFRENTAR O GUARDIAO";
                    break;
                case Exit:
                    if (!p->open(m.flags)) {
                        key = false;
                        hint = p->lock == Gate      ? "ABRIR PELA PONTE"
                               : p->lock == Passage ? "ABRIR PELO JARDIM"
                                                    : "LIBERE O ARQUIVO OU O CORO";
                    } else if (p->hidden && !(m.flags & Discovered))
                        hint = "INVESTIGAR";
                    else {
                        snprintf(travel, sizeof travel, "%s%s",
                                 level(p->target).find(Exit, p->id)->target < 0 ? "QUEDA - " : "",
                                 level(p->target).name);
                        hint = travel;
                    }
                    break;
                default:
                    break;
                }
            } else if (m.site == Spring && m.time < 7)
                hint = "SALTO CURTO OU MANTIDO";
            if (j.notice && !j.failed)
                ui.text(width - 157, 106, "SALVO", 0x8de9d6, 2);
            if (hint) {
                char row[80];
#ifdef PS4
                const char *prefix = "CIMA   ";
#else
                const char *prefix = "E   ";
#endif
                snprintf(row, sizeof row, "%s%s", key ? prefix : "", hint);
                int half = int(strlen(row)) * 9;
                int y = m.y - m.camY > 1260 ? 171 : 972;
                rect(dst, 960 - half - 30, y - 18, 2 * half + 60, 57, 0x101d2b);
                rect(dst, 960 - half - 30, y - 18, 6, 57, key ? 0x77f3d4 : 0xffc783);
                ui.text(960 - half, y, row, 0xffefd5);
            }
        }
        if (j.fade) {
            int a = int(256 * Motion::ease(float(j.fade) / (j.span - 6)));
            for (int k = 0; k < width * height; k++)
                dst[k] = blend2(dst[k], 0xff080814, a);
        }
    }
};
