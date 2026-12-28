#pragma once
#include "region.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <SDL2/SDL_rwops.h>
#endif
#define JSMN_STATIC
#define JSMN_STRICT
#define JSMN_PARENT_LINKS
#include "third_party/jsmn.h"

// The editor file is also the fallback for the standalone EXE and the console.
// Read JSON only at startup. No paths, images or commands in the project are executed.
#ifdef PORTABLE
#include "data.h"
#else
extern "C" const unsigned char mapStart[], mapEnd[];
#ifdef _WIN32
asm(".section .rdata,\"dr\"");
#else
asm(".section .rodata");
#endif
asm(".balign 16\nmapStart:\n.incbin \"ldtk/Ruinas-do-Silencio.ldtk\"\nmapEnd:\n.text");

#endif

namespace Ruins {
namespace Import {
struct Json {
    const char *data;
    jsmntok_t *tokens;
    int count;
    struct Value {
        const Json *j;
        int i;
        bool valid() const { return i >= 0 && i < j->count; }
        const jsmntok_t &tok() const { return j->tokens[i]; }
        int size() const { return valid() ? tok().size : 0; }
        bool is(jsmntype_t type) const { return valid() && tok().type == type; }
        int len() const { return valid() ? tok().end - tok().start : 0; }
        const char *text() const { return valid() ? j->data + tok().start : ""; }
        bool eq(const char *s) const {
            return is(JSMN_STRING) && int(strlen(s)) == len() && !memcmp(s, text(), len());
        }
        bool same(Value v) const { return len() > 0 && len() == v.len() && !memcmp(text(), v.text(), len()); }
        int num() const {
            if (!is(JSMN_PRIMITIVE) || len() < 1 || len() > 7)
                return -1;
            int n = 0;
            for (int a = 0; a < len(); ++a) {
                int d = text()[a] - '0';
                if (d < 0 || d > 9)
                    return -1;
                n = 10 * n + d;
            }
            return n;
        }
        Value next() const {
            if (!valid())
                return {j, -1};
            int k = i + 1;
            while (k < j->count && j->tokens[k].start < tok().end)
                ++k;
            return {j, k};
        }
        Value first() const { return {j, size() ? i + 1 : -1}; }
        Value operator[](const char *key) const {
            if (is(JSMN_OBJECT)) {
                Value k = first();
                for (int p = 0; p < size() && k.valid(); p++) {
                    Value v{j, k.i + 1};
                    if (k.eq(key))
                        return v;
                    k = v.next();
                }
            }
            return {j, -1};
        }
        Value named(const char *key, const char *name) const {
            if (is(JSMN_ARRAY)) {
                auto v = first();
                for (int a = 0; a < size(); ++a, v = v.next())
                    if (v[key].eq(name))
                        return v;
            }
            return {j, -1};
        }
        Value field(const char *name) const {
            return (*this)["fieldInstances"].named("__identifier", name)["__value"];
        }
    };
};
using V = Json::Value;
inline bool collision(Level &l, V layer) {
    int w = l.w / 16, h = l.h / 16;
    auto csv = layer["intGridCsv"];
    if (!layer["__type"].eq("IntGrid") || layer["__gridSize"].num() != 16 || layer["__cWid"].num() != w ||
        layer["__cHei"].num() != h || !csv.is(JSMN_ARRAY) || csv.size() != w * h)
        return false;
    auto t = csv.first();
    // Maximal equal runs, merged vertically only for solid tiles. Every Platform row has a top.
    for (int y = 0; y < h; ++y) {
        int start = 0, value = 0;
        for (int x = 0; x <= w; ++x) {
            int v = x < w ? t.num() : 0;
            if (x < w)
                t = t.next();
            if (v < 0 || v > 2)
                return false;
            if (v == value)
                continue;
            if (value) {
                Block b{start * 16, y * 16, (x - start) * 16, 16, value == 2};
                bool merged = false;
                if (!b.ledge)
                    for (int k = l.count - 1; k >= 0; --k) {
                        auto &a = l.blocks[k];
                        if (!a.ledge && a.x == b.x && a.w == b.w && a.y + a.h == b.y) {
                            a.h += 16;
                            merged = true;
                            break;
                        }
                    }
                if (!merged) {
                    if (l.count >= Level::maxBlocks - 4)
                        return false;
                    l.blocks[l.count++] = b;
                }
            }
            start = x;
            value = v;
        }
    }
    // A closed boundary remains when an exit is locked, or the player dashes past it.
    l.blocks[l.count++] = {-32, 0, 32, l.h, false};
    l.blocks[l.count++] = {l.w, 0, 32, l.h, false};
    l.blocks[l.count++] = {0, -32, l.w, 32, false};
    l.blocks[l.count++] = {0, l.h, l.w, 32, false};
    return true;
}
inline int code(V v) {
    return v.len() && v.text()[0] >= 'A' && v.text()[0] < 'A' + Count ? v.text()[0] - 'A' : -1;
}
inline bool populate(World &map, V root) {
    auto ls = root["levels"];
    auto vals = root["defs"]["layers"].named("identifier", "Collision")["intGridValues"];
    if (vals.named("identifier", "Solid")["value"].num() != 1 ||
        vals.named("identifier", "Platform")["value"].num() != 2)
        return false;
    if (!ls.is(JSMN_ARRAY) || ls.size() != Count || !root["jsonVersion"].eq("1.5.3"))
        return false;
    V refs[Count][Level::maxPoints]{};
    auto ldt = ls.first();
    for (int k = 0; k < Count; k++, ldt = ldt.next()) {
        auto name = ldt["identifier"];
        int r = code(name);
        if (r < 0 || name.len() < 3 || name.len() > 32)
            return false;
        auto &l = map.levels[r];
        if (l.w)
            return false;
        for (int i = 2; i < name.len(); ++i) {
            char c = name.text()[i];
            l.name[i - 2] = c >= 'a' && c <= 'z' ? c - 32 : c == '_' ? ' ' : c;
        }
        l.mapX = ldt["worldX"].num();
        l.mapY = ldt["worldY"].num();
        if(l.mapX < -1000000 || l.mapX > 1000000 || l.mapY < -1000000 || l.mapY > 1000000)return false;
        l.w = ldt["pxWid"].num();
        l.h = ldt["pxHei"].num();
        if (l.w < 960 || l.h < 640 || l.w > 32768 || l.h > 32768 || l.w % 16 || l.h % 16)
            return false;
        auto layers = ldt["layerInstances"];
        auto col = layers.named("__identifier", "Collision");
        if (!collision(l, col))
            return false;
        auto entities = layers.named("__identifier", "Pontos")["entityInstances"];
        if (!entities.is(JSMN_ARRAY) || entities.size() > Level::maxPoints)
            return false;
        auto e = entities.first();
        for (int j = 0; j < entities.size(); j++, e = e.next()) {
            const char *types[] = {"Passagem",   "Descanso", "Inicio",    "Recompensa", "Fonte",   "Alavanca",
                                   "Objetivo",   "Limiar",   "PisoDuelo", "Guardiao",   "Vespera", "Nacar",
                                   "Marco",      "Segredo",  "Chegada",   "Balsa",      "Guincho", "Retorno",
                                   "Pluma",      "Badalo",   "Sino",      "Impulso",    "Pouso",   "Vidro",
                                   "Ressonador", "Farol"};
            auto type = e["__identifier"];
            int f = 0;
            while (f <= Landmark && !type.eq(types[f]))
                ++f;
            if (f > Landmark)
                continue;
            if ((f == Seat || f == Moth || f == Jelly || f == Start || f == Throne || f == Boss ||
                 f == Floor) &&
                l.find(Feature(f)))
                return false;
            refs[r][l.n] = e;
            Point &p = l.points[l.n++];
            p.kind = Feature(f);
            p.target = -1;
            auto pos = e["px"].first();
            p.x = pos.num();
            p.y = pos.next().num();
            p.w = e["width"].num();
            p.h = e["height"].num();
            if (p.x < 0 || p.y < 0 || p.x >= l.w || p.y >= l.h || p.w < 1 || p.h < 1 || p.w > l.w ||
                p.h > l.h)
                return false;
            if (f == BellStep) {
                auto number = e.field("Nome");
                if (number.len() != 1 || number.text()[0] < '1' || number.text()[0] > '3')
                    return false;
                p.id = number.text()[0] - '0';
            }
            if (f == Exit) {
                p.id = e.field("Passagem").num();
                if (p.id < 1 || p.id > 999)
                    return false;
                auto rule = e.field("Regra");
                p.hidden = rule.eq("Oculta");
                if (rule.eq("Abrir_em_C"))
                    p.lock = Gate;
                else if (rule.eq("Abrir_em_G"))
                    p.lock = Passage;
                else if (rule.eq("E_ou_H"))
                    p.lock = Clasp | Chorus | Victory;
                else if (!rule.eq("Livre") && !rule.eq("Oculta") && !rule.eq("Apenas_B_para_D"))
                    return false;
                if (!e.field("Sentido").eq("SomenteEntrada")) {
                    p.target = code(e.field("Destino"));
                    if (p.target < 0)
                        return false;
                }
                if (p.x == 0 || p.x + p.w == l.w) {
                    p.side = p.x ? Right : Left;
                    p.y += p.h;
                    p.x += p.w / 2;
                } else if (p.y == 0 || p.y + p.h == l.h) {
                    p.side = p.y ? Bottom : Top;
                    p.x += p.w / 2;
                    if (p.side == Top) {
                        int floor = l.h;
                        for (int b = 0; b < l.count; b++) {
                            auto block = l.blocks[b];
                            if (block.y >= p.h && block.y < floor && block.x <= p.x &&
                                block.x + block.w > p.x)
                                floor = block.y;
                        }
                        p.y = floor;
                    }
                } else
                    return false;
            }
            if (f == Lever || f == Objective) {
                p.lock = f == Objective ? (r == Choir ? Chorus : Clasp) : (r == Garden ? Passage : Gate);
            }
            if (f != Floor && f != Jelly && !l.supports(p.x, p.y))
                return false;
        }
    }
    for (int r = 0; r < Count; ++r) {
        auto &l = map.levels[r];
        for (int j = 0; j < l.n; j++) {
            auto &p = l.points[j];
            if (p.target < 0)
                continue;
            auto ref = refs[r][j].field("Chegada")["entityIid"];
            auto &other = map.levels[p.target];
            for (int k = 0; k < other.n; k++)
                if (other.points[k].kind == Arrival && refs[p.target][k]["iid"].same(ref)) {
                    p.spawn = other.points[k].x;
                    p.elevation = other.points[k].y;
                }
            if (!p.elevation || !other.find(Exit, p.id))
                return false;
        }
    }
    auto &a = map.levels[Spring];
    auto &v = map.levels[Vigil];
    // Old 01.12 projects remain playable without new interactive markers.
    if (bool(a.find(Dock)) != bool(v.find(Dock)) || bool(a.find(Lift)) != bool(a.find(Balcony)))
        return false;
    for (int r = 0; r < Count; ++r) {
        auto &l = map.levels[r];
        if ((l.find(Dock) && r != Spring && r != Vigil) ||
            ((l.find(Lift) || l.find(Balcony)) && r != Spring) ||
            bool(l.find(Launch)) != bool(l.find(Landing)))
            return false;
        if (l.find(Chimes))
            for (int k = 1; k <= 3; k++)
                if (!l.find(BellStep, k))
                    return false;
    }
    auto &j = map.levels[Shrine];
    auto floor = j.find(Floor), boss = j.find(Boss), start = j.find(Throne);
    if (!floor || !start || !boss || floor->y != boss->y || floor->y != start->y || floor->x + floor->w > j.w)
        return false;
    return map.levels[Spring].find(Start) && map.levels[Spring].find(Seat);
}
} // namespace Import
inline bool World::load(const char *file) {
    memset(this, 0, sizeof *this);
#ifdef PORTABLE
    const char *src = nullptr;
    size_t len = 0;
#else
    const char *src = (const char *)mapStart;
    size_t len = (size_t)mapEnd - (size_t)mapStart;
#endif
    char *buf = nullptr;
#ifdef _WIN32
    if (SDL_RWops *f = file ? SDL_RWFromFile(file, "rb") : nullptr) {
        auto n = SDL_RWsize(f);
        if (n > 0 && n <= 8 * 1024 * 1024)
            buf = (char *)malloc(n);
        bool ok = buf && SDL_RWread(f, buf, 1, n) == size_t(n);
        SDL_RWclose(f);
        if (!ok) {
            free(buf);
            return false;
        }
        src = buf;
        len = n;
    }
#else
    if (FILE *f = file ? fopen(file, "rb") : nullptr) {
        long n = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
        rewind(f);
        if (n > 0 && n <= 8 * 1024 * 1024)
            buf = (char *)malloc(n);
        bool ok = buf && fread(buf, 1, n, f) == (size_t)n;
        fclose(f);
        if (!ok) {
            free(buf);
            return false;
        }
        src = buf;
        len = n;
    }
#endif
#ifdef PORTABLE
    if (!src) {
        Data map("ldtk/Ruinas-do-Silencio.ldtk");
        if (!map.left)
            return false;
        len = map.left;
        src = buf = (char *)map.owned;
        map.owned = nullptr;
    }
#endif
    jsmn_parser parser;
    jsmn_init(&parser);
    int n = jsmn_parse(&parser, src, len, nullptr, 0);
    auto *tokens = n > 0 && n <= 2000000 ? (jsmntok_t *)malloc(n * sizeof(jsmntok_t)) : nullptr;
    jsmn_init(&parser);
    Import::Json j{src, tokens, n};
    bool ok = tokens && jsmn_parse(&parser, src, len, tokens, n) == n && Import::populate(*this, {&j, 0});
    free(tokens);
    free(buf);
    return ok;
}
} // namespace Ruins
