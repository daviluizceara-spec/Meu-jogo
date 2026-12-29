#pragma once
#include "motion.h"

struct Point2 { float x, y; };
struct Blade { Point2 grip, tip; };
struct Disc { Point2 center; float radius; };

namespace Encounter {
struct FlightProfile {
    float senses, territory, bodyX, bodyY, tellMargin;
    int resetAfter;
};
constexpr FlightProfile moth{815, 1230, 94, 75, 125, 100};
constexpr FlightProfile jelly{784, 1420, 78, 85, 115, 124};

inline bool visible(const Motion &m, float x, float y, float margin) {
    return !m.mapW || (x >= m.cam - margin && x <= m.cam + Motion::viewW + margin &&
                       y >= m.camY - margin && y <= m.camY + Motion::viewH + margin);
}
inline bool present(const Motion &m, Point2 p, const FlightProfile &profile) {
    return fabsf(m.x - p.x) <= profile.territory && fabsf(m.y - 136 - p.y) < 840 &&
           visible(m, p.x, p.y, profile.tellMargin) && m.clearLine(p.x, p.y, m.x, m.y - 136);
}

enum Contact { Free = 0, Wall = 1, CeilingOrFloor = 2 };
inline int fly(const Motion &m, Point2 start, float &x, float &y, const FlightProfile &p) {
    if (!m.mapW)
        return Free;
    const float half = p.bodyX, tall = p.bodyY;
    int hit = Free;
    for (const auto &b : m.layout()) {
        if (b.ledge || start.y + tall <= b.y || start.y - tall >= b.y + b.h)
            continue;
        if (x > start.x && start.x + half <= b.x && x + half > b.x) {
            x = b.x - half;
            hit |= Wall;
        } else if (x < start.x && start.x - half >= b.x + b.w && x - half < b.x + b.w) {
            x = b.x + b.w + half;
            hit |= Wall;
        }
    }
    for (const auto &b : m.layout()) {
        if (b.ledge || x + half <= b.x || x - half >= b.x + b.w)
            continue;
        if (y > start.y && start.y + tall <= b.y && y + tall > b.y) {
            y = b.y - tall;
            hit |= CeilingOrFloor;
        } else if (y < start.y && start.y - tall >= b.y + b.h && y - tall < b.y + b.h) {
            y = b.y + b.h + tall;
            hit |= CeilingOrFloor;
        }
    }
    return hit;
}

struct AttackProfile {
    int tell, duration, first, last, rest;
};
constexpr AttackProfile guardianMoves[] = {
    {89, 49, 12, 44, 96},   // Rush
    {92, 46, 18, 33, 96},   // Reap
    {79, 130, 70, 129, 108}, // Vault
    {122, 74, 5, 55, 116}   // Spires
};
constexpr int firstOrder[] = {0, 1, 2, 3};
constexpr int brokenOrder[] = {3, 2, 1, 0};
constexpr AttackProfile nacarJet{46, 21, 4, 19, 47};
constexpr int mothDiveFirst = 8, mothDiveLifted = 15, mothDiveLast = 32, mothDiveDuration = 38;
}
