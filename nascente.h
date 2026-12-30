#pragma once
#include "calcario.h"
#include "journey.h"
#include "lighting.h"
#ifdef PS4
#include "spring_stream.h"
#endif
#include <string.h>

// One family per inventory row, frames contiguous in variation-major order.
// Premultiplied BGRA, except the L8 light mask. Pivots are in display pixels.
struct Nascente {
    struct Art {
        char name[32];
        int w, h, x, y, layer, count;
        unsigned *data = nullptr;
        ~Art() { free(data); }
        size_t bytes() const { return size_t(w) * h * count * (layer == 45 ? 1 : 4); }
        template <typename Reader> bool read(Reader &f, size_t &allowance, const Nascente *props) {
            int v[6];
            if (!f.read(name, sizeof name) || name[31] || !f.read(v, sizeof v))
                return false;
            w = v[0];
            h = v[1];
            x = v[2];
            y = v[3];
            layer = v[4];
            count = v[5];
            if (w < 1 || w > 2500 || h < 1 || h > 1800 || x < -2500 || x > 3000 || y < -1800 || y > 2100 ||
                count < 1 || count > 16)
                return false;
            size_t n = bytes();
            if (props && props->find(name)) return f.skip(n);
            if (n > allowance) return false;
            allowance -= n;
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
    Art sheets[320];
    unsigned char approved[240 * 180];
    bool originalGrid = true;
    int n = 0;
    Calcario xisto;
    unsigned *walls = nullptr;
    size_t wallBytes = 0;
    const Nascente *sharedProps = nullptr;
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
    const Art *find(const char *name) const {
        for (int i = 0; i < n; ++i)
            if (sheets[i].data && !strcmp(name, sheets[i].name)) return &sheets[i];
        return sharedProps ? sharedProps->find(name) : nullptr;
    }
    const Art &get(const char *name) const {
        if (auto item = find(name)) return *item;
        abort(); // The stream checks the required art before publishing this bank.
    }
    size_t residentBytes() const {
        size_t bytes = wallBytes + size_t(runCount) * sizeof(Run);
        for (int i = 0; i < n; ++i)
            if (sheets[i].data) bytes += sheets[i].bytes();
        for (const auto &p : xisto.pieces)
            if (p.pixels) bytes += size_t(p.w) * p.h * 4;
        return bytes;
    }
    template<class Reader> bool loadSheets(Reader &f, const char *magic, size_t budget, const Nascente *props) {
        char tag[4];
        if (!f.read(tag, 4) || memcmp(tag, magic, 4) || !f.read(&n, 4) || n < 1 || n > 320) return false;
        // Repeated names are valid placements in NAS2. Keep their order.
        for (int i = 0; i < n; ++i)
            if (!sheets[i].read(f,budget,props)) return false;
        return true;
    }
    bool loadProps() {
#ifdef PS4
        Data f("/app0/assets/spring-props.bin");
#else
        Data f("assets/spring-props.bin");
#endif
        return loadSheets(f,"PRP1",2u*1024*1024,nullptr) && n == 4 &&
               find("luz_banco") && find("banco_a") && find("balsa_ativa") && find("balsa_travada");
    }
    bool load(const Nascente *props = nullptr) {
        if (!xisto.load(true)) return false;
        sharedProps = props;
#ifdef PS4
        SpringStream f("/app0/assets/nascente.zbin");
#else
        Data f("assets/nascente.bin");
#endif
        if (!loadSheets(f,"NAS2",64u*1024*1024,props) || !f.read(approved,sizeof approved)) return false;
        const char *required[] = {
            "luz_banco","banco_a","balsa_ativa","balsa_travada",
#ifndef PS4
            "fundo_0","fundo_1","fundo_2","fundo_3","fundo_4","fundo_5",
#endif
            "pulso_banco","guincho_travado","guincho_ativo","retorno","pluma"
        };
        for (const char *key : required) if (!find(key)) return false;
        return true;
    }
    static unsigned over(unsigned dest, unsigned src) {
        unsigned a = src >> 24;
        if (!a)
            return dest;
        if (a == 255)
            return src;
        return 0xff000000 | ((src & 0xffffff) + (blend2(dest, 0, a) & 0xffffff));
    }
    static void overRow(unsigned *dst, const unsigned *src, int count, unsigned color) {
        int x = 0;
#if defined(__SSE2__) && !defined(TRAV_SCALAR)
        const auto zero = _mm_setzero_si128();
        const auto rgb = _mm_set1_epi32(0x00ffffff);
        const auto opaque = _mm_set1_epi32(-16777216);
        const auto full = _mm_set1_epi16(256);
        const auto tint = Light::gains(color);
        for (; x + 4 <= count; x += 4) {
            auto in = _mm_loadu_si128(reinterpret_cast<const __m128i *>(src + x));
            const auto alpha = _mm_srli_epi32(in, 24);
            const auto transparent = _mm_cmpeq_epi32(alpha, zero);
            if (_mm_movemask_epi8(transparent) == 0xffff) continue;
            if (color != 0xffffff) in = Light::grade(in, tint, zero);
            const auto target = reinterpret_cast<__m128i *>(dst + x);
            const auto background = _mm_loadu_si128(target);
            const auto inv = _mm_sub_epi16(full, alpha);
            auto lo = _mm_shufflelo_epi16(_mm_unpacklo_epi32(inv, inv), _MM_SHUFFLE(2,2,0,0));
            lo = _mm_shufflehi_epi16(lo, _MM_SHUFFLE(2,2,0,0));
            auto hi = _mm_shufflelo_epi16(_mm_unpackhi_epi32(inv, inv), _MM_SHUFFLE(2,2,0,0));
            hi = _mm_shufflehi_epi16(hi, _MM_SHUFFLE(2,2,0,0));
            lo = _mm_srli_epi16(_mm_mullo_epi16(_mm_unpacklo_epi8(background, zero), lo), 8);
            hi = _mm_srli_epi16(_mm_mullo_epi16(_mm_unpackhi_epi8(background, zero), hi), 8);
            const auto faded = _mm_and_si128(_mm_packus_epi16(lo, hi), rgb);
            auto result = _mm_or_si128(opaque, _mm_add_epi32(_mm_and_si128(in, rgb), faded));
            result = _mm_or_si128(_mm_and_si128(transparent, background), _mm_andnot_si128(transparent, result));
            _mm_storeu_si128(target, result);
        }
#endif
        for (; x < count; ++x)
            dst[x] = over(dst[x], color == 0xffffff ? src[x] : Light::tint(src[x], color));
    }
    static int px(int v) { return (2 * v + 1) / 3; }
    static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
    static void drawAt(unsigned *buf, const Art &t, int x, int y, int frame = 0, float flow = 0, float wind = 0, unsigned tint = 0xffffff) {
        int l = x < 0 ? -x : 0, r = x + t.w > width ? width - x : t.w;
        if (l >= r || y >= height || y + t.h <= 0)
            return;
        auto src = t.frame(frame);
        for (int j = y < 0 ? -y : 0; j < t.h && y + j < height; j++) {
            float tip = wind ? 1.f - float(j) / t.h : 0;
            int left = wind ? x + int(roundf(wind * tip * tip)) : x;
            int start = left < 0 ? -left : 0, end = t.w + left > width ? width - left : t.w;
            if (end <= start) continue;
            auto out = buf + (j + y) * width + (left + start);
            int sample = j;
            if (flow != 0) {
                // Advect highlights down the falls without moving the lip or base.
                float wave = sinf(j * .048f - flow * 5.1f) + .65f * sinf(j * .091f - flow * 8.6f);
                sample += int(wave * 2.7f * sinf(pi * j / t.h));
            }
            auto in = src + clamp(sample, 0, t.h - 1) * t.w + start;
            if (t.layer == 0)
                memcpy(out, in, (end - start) * 4);
            else
                overRow(out, in, end - start, tint);
        }
    }
    void put(Ink ink, const char *name, int x, int y, int frame = 0, int dx = 0, int dy = 0) const {
        auto &t = get(name);
        drawAt(ink.buf, t, ink.project(x - ink.cx) - t.x + dx, ink.project(y - ink.cy) - t.y + dy, frame);
    }
    void sky(Ink ink) const {
        auto &vista = get("panorama_ruinas");
        int x = clamp(ink.project(ink.cx) / 3, 0, vista.w - width);
        int y = clamp(ink.project(ink.cy) / 5, 0, vista.h - height);
        drawAt(ink.buf, vista, -x, -y);
        drawAt(ink.buf, get("ruinas_distantes"), -clamp(ink.project(ink.cx) / 7, 0, 100),
               783 - ink.project(ink.cy) / 2);
    }
    void planes(Ink ink, int first, int last, float time, bool regional=false,unsigned tint=0xffffff,const Motion *walker=nullptr) const {
        for (int i = 0; i < n; ++i) {
            auto &t = sheets[i];

            if (t.layer < first || t.layer > last || t.layer == 30)
                continue;
            // These props belonged to the old arch and lantern. The new
            // panorama removes the arch, and the fountain occupies the lamp site.
            if (regional && (!strcmp(t.name,"cachoeira_fina_02") || !strcmp(t.name,"lampiao_02")))
                continue;
            float speed = t.layer < 20 ? .82f : t.layer == 70 ? 1.09f : 1.f;
            int x = t.x - ink.project(ink.cx * speed), y = t.y - ink.project(ink.cy * speed);
            float flow = 0;
            if (t.layer == 44) {
                x += int(15 * sinf(time * .82f + i));
                y += int(18 * sinf(time * 1.26f + i));
            } else if (t.layer == 19 || t.layer == 36) {
                if (!strcmp(t.name, "nevoa"))
                    x += int(25 * sinf(time * .38f + i));
                else if (!strncmp(t.name, "cachoeira", 9))
                    flow = time + i;
                else
                    y += int(2 * sinf(time * 5.f + i));
            }
            float wind = 0;
            if (!strncmp(t.name,"folhas_",7) || !strncmp(t.name,"grama_",6) ||
                !strncmp(t.name,"planta_",7) || !strncmp(t.name,"flores_",7)){
                wind = t.h * .037f * (sinf(1.65f*time + .009f*t.x) + .28f*sinf(3.1f*time + i));
                if(walker){
                    float dx=t.x+t.w*.5f-walker->x*ink.zoom,dy=t.y+t.h-walker->y*ink.zoom;
                    wind+=t.h*limit(walker->vx/2500,-.23f,.23f)*Motion::ease(1-fabsf(dx)/116)*Motion::ease(1-fabsf(dy)/86);
                }
            }
            if (t.layer == 40)
                lightPool(ink,x+t.w/2,y+t.h/2,t.w*2/3,t.h*3/4,0xff060c19,153);
            drawAt(ink.buf, t, x, y, 0, flow, wind,tint);
        }
    }

    // Console cache contains just the visible spans. Validate before publishing
    // either pointer, so a short read never leaves a partially drawable room.
    bool loadMasonry(const Ruins::Level &level,const char *path) {
        static_assert(sizeof(Run)==16 && sizeof(unsigned)==4,"Terrain format");
        if(walls)return runs!=nullptr;
        Data file(path);
        int header[6];
        if(!file.read(header,sizeof header)||header[0]!=0x314e5354||
           header[1]!=px(level.w)||header[2]!=px(level.h)||unsigned(header[5])>1)return false;
        int w=header[1],h=header[2],rows=header[3],pixels=header[4];
        if(rows<=0||rows>65536||pixels<rows||pixels>12000000||pixels>1LL*w*h)return false;
        auto lines=static_cast<Run*>(malloc(sizeof(Run)*rows));
        if(!lines||!file.read(lines,sizeof(Run)*rows)){free(lines);return false;}
        int end=0,lastY=-1,lastX=0;
        for(int i=0;i<rows;i++){
            auto &r=lines[i];
            if(r.y<0||r.y>=h||r.y<lastY||(r.y==lastY&&r.x<lastX)||
               r.x<0||r.x>=w||r.length<1||r.length>w-r.x||r.offset!=end||r.length>pixels-end){
                free(lines);return false;
            }
            lastY=r.y;lastX=r.x+r.length;end+=r.length;
        }
        if(end!=pixels){free(lines);return false;}
        auto data=static_cast<unsigned*>(malloc(4u*pixels));
        if(!data){free(lines);return false;}
        for(int pos=0;pos<pixels;){
            int n=clamp(pixels-pos,1,16384);
            if(!file.read(data+pos,n*4)){free(lines);free(data);return false;}
            pos+=n;
        }
        ww=w;wh=h;originalGrid=header[5];runCount=rows;wallPixels=pixels;
        runs=lines;walls=data;wallBytes=size_t(pixels)*4;
        return true;
    }
    // Build the masonry once from the loaded IntGrid. The mask excludes one-way platforms.
    bool prepare(const Ruins::Level &level) {
#ifdef PS4
        return loadMasonry(level,"/app0/assets/terrain.bin");
#else
        int cols = level.w / 16, rows = level.h / 16;
        if (walls)
            return runs != nullptr;
        ww = px(level.w);
        wh = px(level.h);
        wallBytes = size_t(ww) * wh * 4;
        if (wallBytes > 32u * 1024 * 1024) return false;
        walls = (unsigned *)calloc(1, wallBytes);
        if (!walls)
            return false;
        auto grid = (unsigned char *)calloc(cols * rows, 1);
        if (!grid)
            return false;
        for (int i = 0; i < level.count; ++i) {
            const auto &b = level.blocks[i];
            if (b.x < 0 || b.y < 0 || b.x >= level.w || b.y >= level.h)
                continue;
            for (int y = b.y / 16; y < (b.y + b.h) / 16; y++)
                memset(grid + y * cols + b.x / 16, b.ledge ? 2 : 1, b.w / 16);
        }
        originalGrid = cols == 240 && rows == 180 && !memcmp(grid, approved, sizeof approved);
        for (int i = 0; i < cols * rows; ++i)
            grid[i] = grid[i] == 1 ? 255 : 0;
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
        // Blend adjacent rock interiors at build-up time. Keep all solid cells opaque.
        const Art *tiles[] = {&get("fundo_0"), &get("fundo_1"), &get("fundo_2"),
                              &get("fundo_3"), &get("fundo_4"), &get("fundo_5")};
        for (int y = 0, j = 0; y < wh; y += 168, ++j)
            for (int x = -(j % 2) * 111, i = 0; x < ww; x += 228, ++i) {
                auto &tile = *tiles[(i * 5 + j * 3 + i * j % 5) % 6];
                auto src = tile.frame(0);
                for (int v = 0; v < tile.h && y + v < wh; ++v)
                    for (int u = x < 0 ? -x : 0; u < tile.w && x + u < ww; ++u) {
                        auto &p = walls[(y + v) * ww + x + u];
                        unsigned q = src[v * tile.w + ((i + j) % 2 ? u : tile.w - u - 1)];
                        int weight = (x <= 0 ? 32 : clamp(u,0,32)) * (y == 0 ? 32 : clamp(v,0,32)) / 4;
                        p = blend2(p, q, weight);
                    }
            }
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < cols; ++x) {
                int dist = grid[y * cols + x];
                int shade = clamp(62 + dist * 10, 0, 224);
                for (int j = px(y*16); j < px((y+1)*16); ++j)
                    for (int i = px(x*16); i < px((x+1)*16); ++i) {
                        auto &p = walls[j * ww + i];
                        p = dist ? blend2(p, 0xff080e1e, shade) : 0;
                    }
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
        if (compact) { walls = compact; wallBytes = size_t(wallPixels) * 4; }
        for (int i = 0; i < n; i++)
            if (sheets[i].layer == 30) {
                free(sheets[i].data);
                sheets[i].data = nullptr;
            }
        return true;
#endif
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
    // Quadratic falloff in screen space for occlusion, contact shadows and lamp light.
    static void lightPool(Ink ink, int x, int y, int rx, int ry, unsigned color, int strength) {
        if (rx <= 0 || ry <= 0 || x + rx <= 0 || x - rx >= width) return;
        float sx = 1.f / (rx * rx), sy = 1.f / (ry * ry);
        for (int j = clamp(y-ry,0,height); j < y+ry && j < height; ++j) {
            float span = 1.f - (j-y)*(j-y)*sy;
            int half = int(rx * sqrtf(span > 0 ? span : 0));
            for (int i = clamp(x-half,0,width); i < x+half && i < width; ++i) {
                float f = span - (i-x)*(i-x)*sx;
                auto &p = ink.buf[j*width+i];
                p = blend2(p,color,int(strength*f*f));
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
    void draw(Ink ink, const Motion &m, const Calcario &stone, int rest, bool regional=false,bool reactive=false) {
        using namespace Ruins;
        auto &levelA = level(Spring);
        if (!walls && !prepare(levelA))
            return;
        int tick = int(m.time * 12.f + .0001f);
        if (!regional) sky(ink);
        auto point = [&](Feature f, const char *name, int frame = 0, int dx = 0, int dy = 0, int id = 0) {
            if (auto p = levelA.find(f, id))
                put(ink, name, p->x, p->y, frame, dx, dy);
        };
        planes(ink, regional ? 19 : 18, 19, m.time, regional);
        masonry(ink);
        // An external LDtk override may move the floor. Never show stale platforms there.
        if (originalGrid) {
            planes(ink, 34, 44, m.time, regional,0xffffff,reactive?&m:nullptr);
            auto lamp = [&](int x, int y, int radius) {
                lightPool(ink,ink.project(x-ink.cx),ink.project(y-ink.cy),radius,radius,
                          0xffffa34c,55 + int(5*sinf(m.time*4 + x)));
            };
            lamp(1450,1175,152);
            lamp(3080,1500,142);
            lamp(2460,2520,119);
            lamp(795,1430,75);
            lamp(417,630,128);
        } else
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
        if (!regional || lift) point(Lift, lift ? "guincho_ativo" : "guincho_travado", 0, lift ? 5 : -5);
        point(Balcony, "retorno");
        if (!(m.flags & Plume))
            point(Crest, "pluma", tick);
    }
    void foreground(Ink ink,unsigned tint=0xffffff) const {
        if (originalGrid)
            planes(ink, 70, 70, 0,false,tint);
    }
};
