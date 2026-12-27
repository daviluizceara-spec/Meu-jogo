#pragma once
#include "ink.h"

// Piece widths are the painted contact widths, not the transparent PNG canvases.
// All offsets below are display pixels at Room::zoom. No per-frame resampling.
struct Calcario {
    enum { Floor = 0, Step = 4, Left = 7, Right = 9, Count = 11 };
    Piece pieces[Count];
    bool schist = false;
    bool load(bool dark = false) {
        schist = dark;
#ifdef PS4
        Data data(dark ? "/app0/assets/xisto.bin" : "/app0/assets/calcario.bin");
#else
        Data data(dark ? "assets/xisto.bin" : "assets/calcario.bin");
#endif
        for (auto &p : pieces)
            if (!p.read(data) || p.t < 0 || p.t >= p.h || p.w < 20)
                return false;
        return true;
    }
    void blit(unsigned *dst, int id, int x, int y, int begin, int end) const {
        const auto &p = pieces[id];
        int x0 = x > begin ? x : begin, x1 = x + p.w < end ? x + p.w : end;
        if (x0 < 0)
            x0 = 0;
        if (x1 > width)
            x1 = width;
        if (x0 >= x1)
            return;
        y -= p.t;
        for (int j = y < 0 ? -y : 0; j < p.h && y + j < height; ++j) {
            auto out = dst + (y + j) * width;
            auto row = p.pixels + j * p.w;
            for (int i = x0; i < x1; ++i) {
                // The brace of the second left cap faces out in the supplied sheet.
                unsigned src = row[!schist && id == Left + 1 ? p.w - 1 - (i - x) : i - x];
                unsigned a = src >> 24;
                if (a == 255)
                    out[i] = src;
                else if (a)
                    out[i] = 0xff000000 | ((src & 0xffffff) + (blend2(out[i], 0, a) & 0xffffff));
            }
        }
    }

    static bool joined(Motion::Layout layout, int x, int y) {
        for (auto b : layout)
            if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h)
                return true;
        return false;
    }

    void surface(Ink ink, Motion::Layout layout, int x, int y, int end, bool ledge) const {
        int a = ink.project(x - ink.cx), b = ink.project(end - ink.cx), top = ink.project(y - ink.cy);
        if (b <= 0 || a >= width || top < -64 || top >= height + 20)
            return;
        int seed = (x / 16) * 7 + (y / 16) * 5;
        int left = Left + (seed % 2), right = Right + ((seed / 3) % 2);
        bool capL = ledge && !joined(layout, x - 1, y);
        bool capR = ledge && !joined(layout, end, y);
        // Overlap opaque edges. Keep the module count independent of camera rounding.
        int start = capL ? pieces[left].w - 5 : 0;
        int tail = capR ? pieces[right].w - 5 : 0;
        int length = ink.project(end - x) - start - tail;
        int from = a + start, to = b - tail;
        // Stagger arches, roots and rubble instead of cycling the same four slabs.
        constexpr int masonry[] = {0, 1, 2, 3, 0, 2, 1, 3, 1, 0, 3, 2};
        auto tile = [&](int i) { return ledge ? Step + (seed + i) % 3 : Floor + masonry[(seed + i) % 12]; };
        int n = 1, total = pieces[tile(0)].w;
        while (total < length + 1)
            total += pieces[tile(n++)].w - 4;
        int offset = 0;
        for (int i = 0; i < n; i++) {
            int id = tile(i);
            int overlap = n == 1 ? (total - length) / 2 : (total - length - 1) * i / (n - 1);
            blit(ink.buf, id, from + offset - overlap, top, from, to);
            offset += pieces[id].w - 4;
        }
        if (capL)
            blit(ink.buf, left, a, top, a, b);
        if (capR)
            blit(ink.buf, right, b - pieces[right].w, top, a, b);
    }
};
