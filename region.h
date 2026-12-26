#pragma once
#include "motion.h"

namespace Ruins {
enum Site { Spring, Bell, Bridge, Steps, Archive, Canal, Garden, Choir, Vigil, Shrine, Count };
enum Feature { Exit, Arch, Seal, Seat, Hidden, Relic, Font, Throne };
enum Flag { Gate = 1, Passage = 2, Feather = 4, Victory = 8, Discovered = 16, Chorus = 32 };
struct Door {
    Feature kind;
    int site, x, y, target = -1, spawn = 0, height = 900;
};
// Each facing pair describes both the art placement and the receiving ledge.
// Hidden arches are only indicated by the glint between the branches.
constexpr Door doors[] = {{Seat, Spring, 690, 900},
                          {Exit, Spring, 4640, 900, Bell, 210},
                          {Exit, Bell, 0, 900, Spring, 4430},
                          {Exit, Bell, 4640, 900, Bridge, 210},
                          {Seat, Bell, 1030, 900},
                          {Arch, Bell, 2660, 410, Archive, 230},
                          {Seal, Bell, 3790, 900, Vigil, 650},
                          {Exit, Bridge, 0, 900, Bell, 4430},
                          {Exit, Bridge, 4640, 900, Steps, 210},
                          {Exit, Steps, 0, 900, Bridge, 4430},
                          {Exit, Steps, 4640, 900, Choir, 210},
                          {Seal, Steps, 3740, 900, Garden, 3970},
                          {Arch, Archive, 230, 900, Bell, 2660, 410},
                          {Exit, Archive, 4640, 900, Canal, 210},
                          {Hidden, Archive, 3300, 235, Garden, 240},
                          {Exit, Canal, 0, 900, Archive, 4430},
                          {Arch, Canal, 4300, 900, Choir, 1480},
                          {Font, Canal, 2280, 310},
                          {Arch, Garden, 240, 900, Archive, 3300, 235},
                          {Relic, Garden, 2280, 470},
                          {Seal, Garden, 3970, 900, Steps, 3740},
                          {Arch, Choir, 1480, 900, Canal, 4300},
                          {Exit, Choir, 0, 900, Steps, 4430},
                          {Exit, Choir, 4640, 900, Vigil, 210},
                          {Exit, Vigil, 0, 900, Choir, 4430},
                          {Seal, Vigil, 650, 900, Bell, 3790},
                          {Seat, Vigil, 2070, 900},
                          {Throne, Vigil, 4090, 900, Shrine, 726}};
constexpr int monsters[Count] = {0, 0, 1, 0, 2, 2, 0, 3, 0, 0};
constexpr int restX(int id) { return id == Vigil ? 2070 : id == Bell ? 1030 : 690; }
constexpr bool canRest(int id) { return id == Spring || id == Bell || id == Vigil; }
constexpr int key(int site) { return site == Steps || site == Garden ? Passage : Gate; }
// The quiet western terraces of the spring and the vigil are reserved for later staging.
constexpr Block ground = {0, 900, 4640, 640, false}, west = {-200, -1500, 200, 3200, false},
                east = {4640, -1500, 200, 3200, false};
constexpr Block spring[] = {ground, west, east, {1810, 732, 575, 168, false}, {2770, 594, 525, 72, true}};
constexpr Block bell[] = {ground, west, east, {1700, 665, 473, 70, true}, {2350, 410, 643, 78, true}};
constexpr Block bridge[] = {ground, west, east};
constexpr Block steps[] = {{0, 900, 1150, 620, false},
                           west,
                           east,
                           {1100, 685, 560, 830, false},
                           {1930, 510, 425, 95, true},
                           {2800, 630, 565, 900, false},
                           {3300, 900, 1340, 620, false}};
constexpr Block archive[] = {ground,
                             west,
                             east,
                             {1000, 684, 427, 70, true},
                             {1650, 515, 385, 70, true},
                             {2300, 345, 384, 70, true},
                             {3020, 235, 550, 82, true}};
constexpr Block canal[] = {ground,
                           west,
                           east,
                           {730, 690, 440, 70, true},
                           {1350, 494, 420, 70, true},
                           {2020, 310, 520, 70, true},
                           {3090, 496, 355, 72, true},
                           {3640, 696, 401, 70, true}};
constexpr Block garden[] = {
    ground, west, east, {1260, 690, 460, 66, true}, {1950, 470, 666, 90, true}, {2910, 690, 460, 66, true}};
constexpr Block choir[] = {ground, west, east};
constexpr Block vigil[] = {ground, west, east, {2730, 704, 433, 196, false}};
template <int N> constexpr Motion::Layout layout(const Block (&a)[N]) { return {N, a}; }
constexpr Motion::Layout layouts[] = {layout(spring),  layout(bell),       layout(bridge), layout(steps),
                                      layout(archive), layout(canal),      layout(garden), layout(choir),
                                      layout(vigil),   layout(vaultBlocks)};
} // namespace Ruins
