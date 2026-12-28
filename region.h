#pragma once
#include "motion.h"
#include <string.h>

namespace Ruins {
enum Site { Spring, Bell, Bridge, Steps, Archive, Canal, Garden, Choir, Vigil, Shrine, Count };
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
    Moth,
    Jelly,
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
    Landmark
};
enum Side { Inside, Left, Right, Top, Bottom };
struct Point {
    Feature kind;
    int x, y, w, h, id, target, spawn, elevation, lock;
    Side side;
    bool hidden;
    bool open(int flags) const { return target >= 0 && (!lock || (lock & flags)); }
};
struct Level {
    static constexpr int maxBlocks = 512, maxPoints = 64;
    Block blocks[maxBlocks];
    Point points[maxPoints];
    int w, h, count, n;
    int mapX, mapY;
    char name[32];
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
struct World {
    Level levels[Count];
    bool load(const char *file);
};
inline World &world() {
    static World map{};
    return map;
}
inline const Level &level(int id) {
    return world().levels[id];
}
inline bool canRest(int id) {
    return id >= 0 && id < Count && level(id).find(Seat);
}
} // namespace Ruins
