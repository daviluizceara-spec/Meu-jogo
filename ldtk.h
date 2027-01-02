#pragma once
#include "region.h"
#include <stdio.h>
#include <stdlib.h>
#include <utility>
#include <algorithm>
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
        std::string str() const { return is(JSMN_STRING) ? std::string(text(), len()) : std::string(); }
        int coordinate() const {
            if (is(JSMN_PRIMITIVE) && len() > 1 && text()[0] == '-') {
                int out = 0;
                if (len() > 8) return -1000001;
                for (int k = 1; k < len(); ++k) {
                    int digit = text()[k] - '0';
                    if (digit < 0 || digit > 9) return -1000001;
                    out = out * 10 + digit;
                }
                return -out;
            }
            int out = num();
            return out < 0 ? -1000001 : out;
        }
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
inline bool populate(World &map, V root) {
    auto vals = root["defs"]["layers"].named("identifier", "Collision")["intGridValues"];
    if (vals.named("identifier", "Solid")["value"].num() != 1 ||
        vals.named("identifier", "Platform")["value"].num() != 2 ||
        !root["jsonVersion"].eq("1.5.3"))
        return false;

    struct Source { V level; int region; };
    std::vector<Source> sources;
    int campaign = -1;
    auto registerRegion = [&](std::string key, std::string name, V levels) {
        if (!levels.is(JSMN_ARRAY) || !levels.size() || !validKey(key) ||
            size_t(levels.size()) > 4096 - sources.size()) return false;
        for (auto &item : map.regions)
            if (item.key == key) return false;
        int index = int(map.regions.size());
        if (key == "ruinas") campaign = index;
        map.regions.push_back({key, name, {}});
        for (auto ldt = levels.first(); ldt.valid() && ldt.tok().start < levels.tok().end; ldt = ldt.next())
            sources.push_back({ldt, index});
        return true;
    };
    auto top = root["levels"];
    if (top.size() && !registerRegion("ruinas", "Ruínas do Silêncio", top)) return false;
    auto worlds = root["worlds"];
    for (auto item = worlds.first(); item.valid() && item.tok().start < worlds.tok().end; item = item.next())
        if (!registerRegion(item["iid"].str(), item["identifier"].str(), item["levels"])) return false;
    if (sources.empty()) return false;

    map.levels.resize(Count);
    std::map<std::string, int> editorIds;
    std::vector<int> slots;
    for (const auto &source : sources) {
        auto ldt = source.level;
        auto name = ldt["identifier"].str();
        auto key = ldt.field("SalaId").str();
        auto iid = ldt["iid"].str();
        int role = -1;
        for (int i = 0; i < Count; ++i)
            if (key == campaignRooms[i].id ||
                (source.region == campaign && key.empty() && name == campaignRooms[i].editor)) role = i;
        if (role >= 0) key = campaignRooms[role].id;
        if (key.empty()) key = iid;
        if (!validKey(key) || !validKey(iid) || name.empty() || name.size() >= sizeof(Level::name))
            return false;
        int slot = role >= 0 ? role : int(map.levels.size());
        if (role < 0) map.levels.emplace_back();
        if (!map.byKey.emplace(key, slot).second || !editorIds.emplace(iid, slot).second) return false;
        auto &l = map.levels[slot];
        if (!l.key.empty()) return false;
        l.key = key;
        constexpr const char *prologueKeys[]={"P0_Limiar","P1_Passagem","P2_Terraco"};
        for(int k=0;k<3;++k)if(key==prologueKeys[k])l.prologue=k;
        auto blockout = ldt.field("Blockout");
        l.blockout = blockout.is(JSMN_PRIMITIVE) && blockout.len() == 4 && !memcmp(blockout.text(), "true", 4);
        l.panorama = ldt.field("Panorama").str();
        if (!l.panorama.empty() && !validKey(l.panorama)) return false;
        l.region = source.region;
        l.profile = role >= 0 ? role : Bell;
        auto profile = ldt.field("Perfil").str();
        if (role < 0 && !profile.empty()) {
            bool found = false;
            for (int i = 0; i < Count; ++i)
                if (profile == campaignRooms[i].id) { l.profile = i; found = true; break; }
            if (!found) return false;
        }
        map.rooms.push_back(slot);
        map.regions[source.region].rooms.push_back(slot);
        slots.push_back(slot);
        int from = role >= 0 && name == campaignRooms[role].editor ? 2 : 0;
        for (size_t i = from; i < name.size(); ++i) {
            char c = name[i];
            l.name[i - from] = c >= 'a' && c <= 'z' ? c - 32 : c == '_' ? ' ' : c;
        }
        l.mapX = ldt["worldX"].coordinate();
        l.mapY = ldt["worldY"].coordinate();
        if(l.mapX < -1000000 || l.mapX > 1000000 || l.mapY < -1000000 || l.mapY > 1000000)return false;
        l.w = ldt["pxWid"].num();
        l.h = ldt["pxHei"].num();
        if (l.w < 960 || l.h < 640 || l.w > 32768 || l.h > 32768 || l.w % 16 || l.h % 16)
            return false;
    }
    std::sort(map.rooms.begin(), map.rooms.end());
    std::vector<std::vector<V>> refs(map.levels.size());
    for (size_t i = 0; i < sources.size(); ++i) {
        int r = slots[i];
        auto &l = map.levels[r];
        auto ldt = sources[i].level;
        auto layers = ldt["layerInstances"];
        auto col = layers.named("__identifier", "Collision");
        if (!collision(l, col))
            return false;
        auto entities = layers.named("__identifier", "Pontos")["entityInstances"];
        if (!entities.is(JSMN_ARRAY) || entities.size() > Level::maxPoints)
            return false;
        auto e = entities.first();
        int spawns=0;
        for (int j = 0; j < entities.size(); j++, e = e.next()) {
            const char *types[] = {"Passagem",   "Descanso", "Inicio",    "Recompensa", "Fonte",   "Alavanca",
                                   "Objetivo",   "Limiar",   "PisoDuelo", "Guardiao",   "CascoDeVertente", "SaltadorDeJunco",
                                   "Marco",      "Segredo",  "Chegada",   "Balsa",      "Guincho", "Retorno",
                                   "Pluma",      "Badalo",   "Sino",      "Impulso",    "Pouso",   "Vidro",
                                   "Ressonador", "Farol", "Esporideo", "Carretel", "AnelDeCorda", "TensorDeCorda", "PonteDeCorda", "PortaoDeCorda", "DepositoDeCorda", "DicaContextual", "QuebravelPrologo", "PrologoSentinela"};
            auto type = e["__identifier"];
            int f = 0;
            while (f <= SentinelSpawn && !type.eq(types[f]))
                ++f;
            if (f > SentinelSpawn)
                continue;
            if ((f == Seat || f == Start || f == Throne || f == Boss ||
                 f == Floor) &&
                l.find(Feature(f)))
                return false;
            if((f==CascoSpawn||f==JuncoSpawn||f==EsporoSpawn||f==SentinelSpawn) && ++spawns>3)return false;
            refs[r].push_back(e);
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
            if(f>=TutorialHint){
                if(l.prologue<0)return false;
                p.key=e.field("Nome").str();
                if(!validKey(p.key))return false;
            }
            if (f == Exit) {
                p.key = e.field("PassagemId").str();
                if (p.key.empty() && r < Count) {
                    p.id = e.field("Passagem").num();
                    if (p.id < 1 || p.id > 999) return false;
                    p.key = "ruinas.passagem." + std::to_string(p.id);
                }
                if (!validKey(p.key) || p.key.size() > 80) return false;
                for (int k = 0; k + 1 < l.n; ++k)
                    if (l.points[k].kind == Exit && l.points[k].key == p.key) return false;
                auto power = e.field("Habilidade").str();
                if (!power.empty()) {
                    if (power == "dash") p.need = Abilities::Dash;
                    else if (power == "parede") p.need = Abilities::Wall;
                    else if (power == "dash-duplo") p.need = Abilities::DoubleDash;
                    else return false;
                }
                auto rule = e.field("Regra");
                p.hidden = rule.eq("Oculta");
                if (r < Count && rule.eq("Abrir_em_C"))
                    p.lock = Gate;
                else if (r < Count && rule.eq("Abrir_em_G"))
                    p.lock = Passage;
                else if (r < Count && rule.eq("E_ou_H"))
                    p.lock = Clasp | Chorus | Victory;
                else if (!rule.str().empty() && !rule.eq("Livre") && !rule.eq("Oculta") && !rule.eq("Apenas_B_para_D"))
                    return false;
                if (r == Steps && p.id == 10) p.need = Abilities::Dash;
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
                if (r < Count)
                    p.lock = f == Objective ? (r == Choir ? Chorus : Clasp) : (r == Garden ? Passage : Gate);
                else if (e.field("Estado").str().empty())
                    return false;
            }
            if (f == Exit || f == Lever || f == Objective) {
                p.state = e.field("Estado").str();
                if (!p.state.empty() && !validKey(p.state)) return false;
            }
            if(f>=RopeGift && f<=RopeLoot) {
                p.key=e.field("Nome").str();
                if(!validKey(p.key))return false;
                for(int k=0;k+1<l.n;++k)
                    if(l.points[k].kind==f && l.points[k].key==p.key)return false;
            }
            if (f != Floor && f!=RopeAnchor && f!=RopePull && f!=RopeGate && f!=RopeBridge && !l.supports(p.x, p.y))
                return false;
        }
    }
    std::map<std::string, std::vector<std::pair<int,int>>> ends;
    for (int r : map.rooms) {
        auto &l = map.levels[r];
        for (int j = 0; j < l.n; ++j) {
            auto &p = l.points[j];
            if (p.kind != Exit) continue;
            auto &endpoints = ends[p.key];
            if (endpoints.size() == 2) return false;
            endpoints.emplace_back(r, j);
            auto input = refs[r][j];
            auto direction = input.field("Sentido").str();
            if (direction == "SomenteEntrada") {
                if (input.field("Chegada")["entityIid"].is(JSMN_STRING) ||
                    !input.field("Destino").str().empty()) return false;
                continue;
            }
            if (!direction.empty() && direction != "SomenteSaida" && direction != "Ambos") return false;
            auto arrival = input.field("Chegada");
            auto it = editorIds.find(arrival["levelIid"].str());
            if (it == editorIds.end()) return false;
            p.target = it->second;
            const auto &other = map.levels[p.target];
            auto region = arrival["worldIid"].str();
            if (!region.empty() && other.region != campaign && region != map.regions[other.region].key)
                return false;
            auto declared = input.field("Destino").str();
            if (!declared.empty() && declared != other.key &&
                !(r < Count && p.target < Count && declared == std::string(1, campaignRooms[p.target].editor[0])))
                return false;
            auto ref = arrival["entityIid"];
            int matches = 0;
            for (int k = 0; k < other.n; ++k) {
                if (other.points[k].kind == Arrival && refs[p.target][k]["iid"].same(ref)) {
                    p.spawn = other.points[k].x;
                    p.elevation = other.points[k].y;
                    ++matches;
                }
                if (other.points[k].kind == Exit && other.points[k].key == p.key) p.partner = k;
            }
            if (matches != 1 || (p.partner < 0 && direction != "SomenteSaida")) return false;
        }
        if ((l.find(Dock) && r != Spring && r != Vigil) ||
            ((l.find(Lift) || l.find(Balcony)) && r != Spring) ||
            bool(l.find(Launch)) != bool(l.find(Landing)) ||
            (r != Shrine && (l.find(Throne) || l.find(Floor) || l.find(Boss)))) return false;
        if (l.find(Chimes))
            for (int k = 1; k <= 3; ++k)
                if (!l.find(BellStep, k)) return false;
        if (l.find(Start)) {
            if(!l.find(Seat))return false;
            if(map.start<0)map.start=r;
            else if(l.prologue==0 && map.start==Spring)map.start=r;
            else if(!(r==Spring && map.levels[map.start].prologue==0))return false;
        }
    }
    for (int r : map.rooms) {
        const auto &l = map.levels[r];
        for (int j = 0; j < l.n; ++j) {
            const auto &p = l.points[j];
            if (p.target < 0 || p.partner < 0) continue;
            const auto &peer = map.levels[p.target].points[p.partner];
            bool oneWay = refs[r][j].field("Sentido").eq("SomenteSaida");
            if ((oneWay && peer.target >= 0) ||
                (!oneWay && (peer.target != r || peer.partner != j))) return false;
        }
    }
    for (const auto &entry : ends) {
        const auto &endpoints = entry.second;
        const auto &a = map.levels[endpoints[0].first].points[endpoints[0].second];
        if (endpoints.size() == 1) {
            if (a.target < 0) return false;
        } else {
            const auto &b = map.levels[endpoints[1].first].points[endpoints[1].second];
            bool joined = (a.target == endpoints[1].first && a.partner == endpoints[1].second) ||
                          (b.target == endpoints[0].first && b.partner == endpoints[0].second);
            if (!joined) return false;
        }
    }
    if (map.contains(Spring)) {
        auto &a = map.levels[Spring];
        if (bool(a.find(Dock)) != bool(map.contains(Vigil) && map.levels[Vigil].find(Dock)) ||
            bool(a.find(Lift)) != bool(a.find(Balcony))) return false;
    } else if (map.contains(Vigil) && map.levels[Vigil].find(Dock)) return false;
    if (map.contains(Shrine)) {
        auto &j = map.levels[Shrine];
        auto floor = j.find(Floor), boss = j.find(Boss), start = j.find(Throne);
        if (!floor || !start || !boss || floor->y != boss->y || floor->y != start->y || floor->x + floor->w > j.w)
            return false;
    }
    return map.start >= 0;
}
inline bool parse(World &candidate, const char *src, size_t len) {
    jsmn_parser parser;
    jsmn_init(&parser);
    int n = jsmn_parse(&parser, src, len, nullptr, 0);
    auto *tokens = n > 0 && n <= 8000000 ? (jsmntok_t *)malloc(n * sizeof(jsmntok_t)) : nullptr;
    jsmn_init(&parser);
    Import::Json j{src, tokens, n};
    const bool ok = tokens && jsmn_parse(&parser, src, len, tokens, n) == n && Import::populate(candidate, {&j, 0});
    free(tokens);
    return ok;
}
} // namespace Import
inline bool World::load(const char *file) {
    World candidate;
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
        if (n > 0 && n <= 32 * 1024 * 1024)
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
        if (n > 0 && n <= 32 * 1024 * 1024)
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
        if (!map.left || !Import::parse(candidate, reinterpret_cast<const char*>(map.bytes), map.left))
            return false;
        *this = std::move(candidate);
        return true;
    }
#endif
    const bool ok = Import::parse(candidate, src, len);
    free(buf);
    if (ok) *this = std::move(candidate);
    return ok;
}
} // namespace Ruins
