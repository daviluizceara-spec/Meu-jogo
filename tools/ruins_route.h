#pragma once
#include "../journey.h"
#include "boss_route.h"
#include "pair_route.h"
#include <cassert>
// Waypoints request analogue movement, jumps and interaction. They never place the avatar.
struct Expedition {
    enum Act { Walk, Use, Run, Leap, Dash, Gate };
    struct Point {
        int id, x, y;
        Act act;
    };
    int stage = 0, age = 0, hang = 0, duel = 0;
    bool jumped = false;
    Input read(const Journey &j, const Motion &m, const Combat &c, Cut &cut, bool &use) {
        using namespace Ruins;
        static const Point path[] = {
            {Spring, 690, 900, Use},    {Spring, 1590, 900, Walk},  {Spring, 2050, 732, Leap},
            {Spring, 4630, 900, Run},   {Bell, 1030, 900, Use},     {Bell, 1460, 900, Walk},
            {Bell, 1910, 665, Leap},    {Bell, 2110, 665, Walk},    {Bell, 2510, 410, Leap},
            {Bell, 2660, 410, Use},     {Archive, 738, 900, Walk},  {Archive, 1180, 684, Leap},
            {Archive, 1360, 684, Walk}, {Archive, 1810, 515, Leap}, {Archive, 1980, 515, Walk},
            {Archive, 2440, 345, Leap}, {Archive, 2620, 345, Walk}, {Archive, 3130, 235, Leap},
            {Archive, 3300, 235, Use},  {Garden, 1020, 900, Walk},  {Garden, 1470, 690, Leap},
            {Garden, 1650, 690, Walk},  {Garden, 2110, 470, Leap},  {Garden, 2280, 470, Use},
            {Garden, 3970, 900, Gate},  {Garden, 3970, 900, Use},   {Steps, 3490, 900, Walk},
            {Steps, 3080, 630, Leap},   {Steps, 2860, 630, Walk},   {Steps, 2190, 510, Dash},
            {Steps, 1990, 510, Walk},   {Steps, 1480, 685, Leap},   {Steps, 10, 900, Run},
            {Bridge, 10, 900, Run},     {Bell, 1030, 900, Use},     {Bell, 1460, 900, Walk},
            {Bell, 1910, 665, Leap},    {Bell, 2110, 665, Walk},    {Bell, 2510, 410, Leap},
            {Bell, 2660, 410, Use},     {Archive, 4630, 900, Run},  {Canal, 4300, 900, Use},
            {Choir, 4630, 900, Run},    {Vigil, 2070, 900, Use},    {Vigil, 650, 900, Gate},
            {Vigil, 650, 900, Use},     {Bell, 3790, 900, Use},     {Vigil, 2490, 900, Walk},
            {Vigil, 2960, 704, Leap},   {Vigil, 4090, 900, Use},    {Shrine, 726, 900, Walk}};
        if (j.fade || j.wait) {
            if (j.leaving && path[stage].act == Run && path[stage].id == m.site) {
                stage++;
                age = hang = 0;
                jumped = false;
            }
            return {};
        }
        if (m.site == Shrine)
            return bossRoute(c, m, cut);
        if (m.site == Choir && !(j.flags & Chorus))
            return pairRoute(duel++, cut);
        auto p = path[stage];
        assert(p.id == m.site && age < 1300);
        float d = p.x - m.x;
        Input cmd{};
        ++age;
        cmd.axis = limit((d - m.vx * .039f) / 66, -1, 1);
        bool at = fabsf(d) < 34 && fabsf(m.y - p.y) < 1 && m.grounded;
        auto advance = [&]() {
            stage++;
            age = hang = 0;
            jumped = false;
        };
        if (p.act == Run) {
            cmd.axis = p.x > 2300 ? 1 : -1;
        } else if (p.act == Leap || p.act == Dash) {
            if (!jumped && m.grounded) {
                jumped = true;
                hang = 0;
            }
            cmd.jump = jumped && ++hang <= 37;
            cmd.dash = p.act == Dash && hang == 26;
            if (at && jumped && hang > 12)
                advance();
        } else if (p.act == Walk) {
            if (at)
                advance();
        } else if (at && !c.freeze && !m.stun && !m.burst && !j.notice && c.action.kind == Cut::None) {
            if (++hang >= 10) {
                use = true;
                advance();
            }
        }
        if ((m.site == Bridge || m.site == Choir || m.site == Canal || (m.site == Archive && p.act == Run)) &&
            fabsf(d) > 430) {
            float dx = (c.foe.alive() && fabsf(m.x - c.foe.x) < 450 ? c.foe.x : c.nacar.x) - m.x;
            if (fabsf(dx) < 322 && c.action.kind == Cut::None && !m.stun)
                cut = Cut::Across;
            if (fabsf(dx) < 540 && !m.cooldown && age % 23 == 0)
                cmd.dash = true;
        }
        return cmd;
    }
};
