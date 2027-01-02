#pragma once
#include "motion.h"
#include <string.h>
#include <string>
#include <vector>
#include <map>
#include <set>

namespace Ruins {
// Reserved runtime slots for the original campaign's authored compositions.
enum Site { Spring, Bell, Bridge, Steps, Archive, Canal, Garden, Choir, Vigil, Shrine, Count };
struct CampaignRoom { const char *editor, *id, *caption; };
constexpr CampaignRoom campaignRooms[] = {
    {"A_Nascente", "ruinas.nascente", "Nascente"},
    {"B_Atrio", "ruinas.atrio", "Átrio do Sino"},
    {"C_Ponte", "ruinas.ponte", "Ponte"},
    {"D_Abismo", "ruinas.abismo", "Abismo"},
    {"E_Arquivo", "ruinas.arquivo", "Arquivo"},
    {"F_Canal", "ruinas.canal", "Canal"},
    {"G_Jardim", "ruinas.jardim", "Jardim"},
    {"H_Coro", "ruinas.coro", "Coro"},
    {"I_Vigilia", "ruinas.vigilia", "Vigília"},
    {"J_Santuario", "ruinas.santuario", "Santuário"}
};
inline bool validKey(const std::string &id) {
    if (id.empty() || id.size() > 96) return false;
    for (char c : id)
        if (!(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') &&
            !(c >= '0' && c <= '9') && c != '.' && c != '_' && c != '-') return false;
    return true;
}
enum Flag {
    Gate = 1,
    Passage = 2,
    Feather = 4,
    Victory = 8,
    Discovered = 16,
    Chorus = 32,
    Clasp = 64,
    Ferry = 128,
    Chime = 256,
    Wind = 512,
    Glass = 1024,
    Echo = 2048,
    Plume = 4096,
    Limit = 8192
};
enum Feature {
    Exit,
    Seat,
    Start,
    Relic,
    Font,
    Lever,
    Objective,
    Throne,
    Floor,
    Boss,
    CascoSpawn,
    JuncoSpawn,
    Hint,
    Secret,
    Arrival,
    Dock,
    Lift,
    Balcony,
    Crest,
    Chimes,
    BellStep,
    Launch,
    Landing,
    Crystal,
    Resonator,
    Landmark,
    EsporoSpawn, RopeGift, RopeAnchor, RopePull, RopeBridge, RopeGate, RopeLoot,
    TutorialHint, PrologueBreakable, SentinelSpawn,
    Moth=CascoSpawn, Jelly=JuncoSpawn // historical route test aliases
};
enum Side { Inside, Left, Right, Top, Bottom };
using WorldEvents = std::set<std::string>;
struct Point {
    Feature kind;
    int x, y, w, h, id, target, spawn, elevation, lock;
    Side side;
    bool hidden;
    std::string key, state;
    int partner = -1;
    Abilities::Mask need = 0;
    bool open(int flags, const WorldEvents *events = nullptr) const {
        return target >= 0 && (!lock || (lock & flags)) &&
               (state.empty() || (events && events->count(state)));
    }
    bool visible(int flags, const WorldEvents *events) const {
        if (!hidden) return true;
        if (id > 0) return flags & Discovered;
        return events && events->count("descoberta." + key);
    }
};
struct Level {
    static constexpr int maxBlocks = 512, maxPoints = 64;
    int prologue=-1;
    Block blocks[maxBlocks];
    Point points[maxPoints];
    int w, h, count, n;
    int mapX, mapY;
    char name[64];
    std::string key, panorama;
    bool blockout = false;
    int region, profile;
    const Point *find(Feature kind, int number = 0) const {
        for (int i = 0; i < n; ++i)
            if (points[i].kind == kind && (!number || points[i].id == number))
                return points + i;
        return nullptr;
    }
    bool supports(int x, int y) const {
        bool left = false, right = false;
        for (int i = 0; i < count; i++) {
            auto b = blocks[i];
            if (x + 47 <= b.x || x - 47 >= b.x + b.w)
                continue;
            if (!b.ledge && y > b.y && y - 272 < b.y + b.h)
                return false;
            if (b.y == y) {
                left |= b.x <= x - 47;
                right |= b.x + b.w >= x + 47;
            }
        }
        return left && right;
    }
};
struct Region {
    std::string key, name;
    std::vector<int> rooms;
};
struct World {
    std::vector<Level> levels;
    std::vector<Region> regions;
    std::vector<int> rooms;
    std::map<std::string, int> byKey;
    int start = -1;
    bool load(const char *file);
    bool contains(int id) const { return id >= 0 && size_t(id) < levels.size() && levels[id].w; }
    int find(const std::string &id) const {
        auto it = byKey.find(id);
        return it == byKey.end() ? -1 : it->second;
    }
};
inline World &world() {
    static World map{};
    return map;
}
inline const Level &level(int id) {
    return world().levels[id];
}
inline int prologueRoom(int id){return world().contains(id)?level(id).prologue:-1;}
inline const Point *restPoint(int id) {
    return world().contains(id)?level(id).find(id==Shrine?Throne:Seat):nullptr;
}
inline bool canRest(int id) {return restPoint(id)!=nullptr;}
inline unsigned roomSeed(int id) {
    if (id >= 0 && id < Count) return unsigned(id);
    unsigned key = 2166136261u;
    for (unsigned char ch : level(id).key) key = (key ^ ch) * 16777619u;
    return key;
}
inline int profileOf(int id) {
    return id >= 0 && id < Count ? id : world().contains(id) ? level(id).profile : Bell;
}
} // namespace Ruins
