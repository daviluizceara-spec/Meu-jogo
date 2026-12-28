#pragma once
#include "actor.h"
#include "spring_stream.h"
#include "ui/integracao/ui_font.h"
#include "ui/integracao/hud_layout.h"

namespace Interface {
enum Face { Title, Heading, Menu, Body, Small, Label };
enum Image {
    Feather,
    Drop,
    Crest,
    Pointer,
    Seal,
    Chart,
    Book,
    Key,
    Divider,
    Corner,
    Terminal,
    Focus,
    Emblem,
    Filigree
};
constexpr unsigned ivory = 0xefdfc0, muted = 0xbac4cf, gold = 0xb89960, bright = 0xf9e3ad, aqua = 0x62d8cb;
struct Kit {
    struct Sprite {
        int w = 0, h = 0;
        std::vector<unsigned> pixels;
    };
    Sprite art[14];
    trav_ui::Font font[6];
    std::vector<unsigned> background;
    bool ready = false;
    bool load() {
        if (ready)
            return true;
#ifdef PS4
        SpringStream f("/app0/assets/interface.zbin");
#else
        Data f("assets/interface.bin");
#endif
        char tag[4];
        if (!f.read(tag, 4) || memcmp(tag, "TUI1", 4))
            return false;
        for (auto &a : art) {
            if (!f.read(&a.w, 4) || !f.read(&a.h, 4) || a.w <= 0 || a.w > 512 || a.h <= 0 || a.h > 128)
                return false;
            a.pixels.resize(a.w * a.h);
            if (!f.read(a.pixels.data(), a.pixels.size() * 4))
                return false;
        }
        int n, w, h, c;
        if (!f.read(&n, 4) || n <= 0 || n > 4000000)
            return false;
        std::vector<unsigned char> jpeg(n);
        if (!f.read(jpeg.data(), n))
            return false;
        auto p = stbi_load_from_memory(jpeg.data(), n, &w, &h, &c, 4);
        if (!p || w != width || h != height) {
            stbi_image_free(p);
            return false;
        }
        background.resize(width * height);
        for (int i = 0; i < width * height; i++)
            background[i] = 0xff000000 | (p[4 * i] << 16) | (p[4 * i + 1] << 8) | p[4 * i + 2];
        stbi_image_free(p);
        for (auto &face : font)
            if (!face.read(f))
                return false;
        return ready = true;
    }
};
inline Kit &kit() {
    static Kit data;
    return data;
}
struct Canvas {
    unsigned *dst;
    int measure(int face, const std::string &s) const { return kit().font[face].measure(s); }
    void text(int face, int x, int y, const std::string &s, unsigned color = ivory, int align = 0,
              int opacity = 255) const {
        if (align)
            x -= measure(face, s) / align;
        kit().font[face].draw(dst, width, height, width, x, y, s, color, opacity);
    }
    void center(int face, int y, const std::string &s, unsigned color = ivory, int opacity = 255) const {
        text(face, 960, y, s, color, 2, opacity);
    }
    void rect(int x, int y, int w, int h, unsigned color, int opacity = 256) const {
        auto end = std::min(width, x + w);
        for (int j = std::max(0, y); j < std::min(height, y + h); j++)
            for (int i = std::max(0, x); i < end; i++) {
                auto &d = dst[j * width + i];
                d = blend2(d, color | 0xff000000, opacity);
            }
    }
    void icon(int id, int x, int y, bool flip = false, bool invert = false, int opacity = 256,
              int fill = 256) const {
        auto &a = kit().art[id];
        for (int j = 0; j < a.h; j++) {
            if (unsigned(y + j) >= height)
                continue;
            auto row = a.pixels.data() + (invert ? a.h - 1 - j : j) * a.w;
            for (int i = 0; i < a.w; i++) {
                if (unsigned(x + i) >= width)
                    continue;
                unsigned p = row[flip ? a.w - 1 - i : i], alpha = p >> 24;
                if (!alpha)
                    continue;
                if (fill < 256) {
                    unsigned grey = blend2(0, 0xff766879, alpha + 1);
                    p = blend2(grey, p, fill);
                }
                auto &d = dst[(y + j) * width + x + i];
                p = blend2(0, p, opacity);
                d = 0xff000000 | ((p & 0xffffff) + (blend2(d, 0, p >> 24) & 0xffffff));
            }
        }
    }
    void panel(int x, int y, int w, int h) const {
        rect(x, y, w, h, 0x121b27, 247);
        for (int side : {0, 1}) {
            rect(x + 5, y + 5 + side * (h - 11), w - 10, 1, 0x766447);
            rect(x + 5 + side * (w - 11), y + 5, 1, h - 10, 0x766447);
            for (int bottom : {0, 1})
                icon(Corner, x + 6 + side * (w - 66), y + 6 + bottom * (h - 66), side, bottom);
        }
    }
    void header(int baseline, const char *s) const {
        center(Heading, baseline, s);
        icon(Divider, 717, baseline + 3);
    }
    int wrap(int face, int x, int y, int limit, const std::string &s, unsigned color = ivory) const {
        int rows = 0;
        std::string line;
        for (size_t start = 0; start < s.size();) {
            size_t end = s.find(' ', start);
            auto word = s.substr(start, end - start);
            if (!line.empty() && measure(face, line + " " + word) > limit) {
                text(face, x, y + 43 * rows++, line, color);
                line.clear();
            }
            if (!line.empty())
                line += ' ';
            line += word;
            if (end == std::string::npos)
                break;
            start = end + 1;
        }
        text(face, x, y + 43 * rows, line, color);
        return rows + 1;
    }
};
} // namespace Interface
