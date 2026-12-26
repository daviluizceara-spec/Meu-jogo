#pragma once
#include "actor.h"
#include "journal.h"

struct Journey {
    Journal journal;
    int checkpoint = Ruins::Spring, flags = 0, visits = 0;
    unsigned defeated = 0;
    int fade = 0, destination = -1, entrance = 0, elevation = 900, wait = 0, notice = 0;
    bool failed = false, restoring = false, leaving = false;
    static constexpr int span = 32;
    void begin(Combat &c, Motion &m, const char *folder) {
        journal.open(folder);
        flags = journal.current.flags;
        checkpoint = journal.current.rest;
        enter(c, m, checkpoint, Ruins::restX(checkpoint), 900, true);
        fade = span;
    }
    void enter(Combat &c, Motion &m, int id, int x, int y, bool refill) {
        using namespace Ruins;
        auto life = c.life;
        if (id == Shrine)
            c.startBoss(m);
        else {
            c.restart(m, true, monsters[id] & 2);
            m.x = x;
            m.y = y;
            m.face = x > room - 500 ? -1 : 1;
            m.cam = m.followX = limit(x - width * .5f, -148, room - width + 148);
            m.camY = m.followY = limit((y - 900) * .66f, -460, 0);
            if (!(monsters[id] & 1) || (defeated & (1u << (2 * id)))) {
                c.foe.hp = 0;
                c.foe.phase = Vespera::Gone;
            }
            if (!(monsters[id] & 2) || (defeated & (2u << (2 * id)))) {
                c.nacar.hp = 0;
                c.nacar.phase = Nacar::Gone;
            }
            if (id == Archive) {
                c.nacar.x = 2120;
                c.nacar.patrol = -1;
            }
            if (id == Canal)
                c.nacar.x = 2770;
            if (id == Choir && x < 600) {
                c.nacar.x = 1620;
                c.foe.x = 3080;
            }
            if (id == Choir && (flags & Chorus)) {
                c.nacar.hp = c.foe.hp = 0;
                c.nacar.phase = Nacar::Gone;
                c.foe.phase = Vespera::Gone;
            }
            m.terrain = layouts[id];
        }
        if (!refill) {
            life.channel = 0;
            life.bloom = life.wound = 0;
            life.released = false;
            c.life = life;
        } else {
            if (flags & Feather && c.lab.capacity < 6)
                c.lab.capacity = 6;
            c.life.reset(c.lab.capacity);
        }
        m.site = id;
        m.flags = flags;
        wait = 0;
        visits |= 1 << id;
    }
    void store(Motion &m) {
        m.flags = flags;
        failed = !journal.commit(checkpoint, flags);
        notice = failed ? 360 : 164;
    }
    void travel(int id, int x, int y = 900, bool refill = false) {
        destination = id;
        entrance = x;
        elevation = y;
        restoring = refill;
        leaving = true;
        fade = 1;
    }
    void retry(Combat &c, Motion &m) {
        if (m.site < 0) {
            c.resetRoom(m);
            return;
        }
        defeated = 0;
        notice = 0;
        if (m.sanctum && !(flags & Ruins::Victory))
            travel(Ruins::Shrine, 726, 900, true);
        else
            travel(checkpoint, Ruins::restX(checkpoint), 900, true);
    }
    void training(Combat &c, Motion &m) {
        using namespace Ruins;
        fade = notice = wait = 0;
        leaving = false;
        if (m.site >= 0)
            c.startBoss(m);
        else if (!m.arena)
            enter(c, m, checkpoint, restX(checkpoint), 900, true);
        else
            c.switchRoom(m);
    }
    const Ruins::Door *near(const Motion &m) const {
        if (!m.grounded || m.stun || m.burst)
            return nullptr;
        for (auto &d : Ruins::doors)
            if (d.site == m.site && d.kind != Ruins::Exit && fabsf(m.x - d.x) < 158 &&
                fabsf(m.y - d.y) < 16 && !(d.kind == Ruins::Relic && (flags & Ruins::Feather)))
                return &d;
        return nullptr;
    }
    void step(Combat &c, Motion &m, Input in, Cut cut, bool use) {
        using namespace Ruins;
        if (m.site < 0) {
            c.step(m, in, cut);
            return;
        }
        if (fade) {
            if (leaving) {
                if (++fade >= span) {
                    enter(c, m, destination, entrance, elevation, restoring);
                    leaving = false;
                }
            } else
                --fade;
            return;
        }
        if (notice)
            --notice;
        if (wait) {
            c.step(m, {}, Cut::None);
            m.focus = sinf(pi * (wait--) / 96.f);
            return;
        }
        c.step(m, in, cut);
        if (!c.life.alive()) {
            if (c.life.fallen >= 176)
                retry(c, m);
            return;
        }
        if (m.site == Shrine) {
            if (c.boss.state == Guardian::Gone) {
                if (!(flags & Victory)) {
                    flags |= Victory;
                    store(m);
                }
                if (use)
                    travel(Vigil, 4090);
            }
            return;
        }
        if (c.foe.phase == Vespera::Gone)
            defeated |= 1u << (m.site * 2);
        if (c.nacar.phase == Nacar::Gone)
            defeated |= 2u << (m.site * 2);
        if (m.site == Choir && !(flags & Chorus) && c.cleared()) {
            flags |= Chorus;
            store(m);
            c.sounds |= Guardian::Toll;
        }
        if (m.y > 1310) {
            c.receive();
            if (c.life.alive())
                travel(Steps, m.x < 2150 ? 860 : 3550);
            else
                retry(c, m);
            return;
        }
        if (m.stun || c.freeze || c.lab.open)
            return;
        for (auto &d : doors)
            if (d.site == m.site && d.kind == Exit && fabsf(d.x - m.x) <= 70 &&
                (d.x ? in.axis > 0 : in.axis < 0) && m.y > 505 && m.y <= 900) {
                if (d.target == Vigil && !(flags & Chorus))
                    return;
                travel(d.target, d.spawn);
                return;
            }
        if (!use || cut != Cut::None || c.action.kind != Cut::None)
            return;
        auto door = near(m);
        if (!door)
            return;
        auto &d = *door;
        if (d.kind == Seat) {
            wait = 96;
            checkpoint = m.site;
            defeated = 0;
            c.life.reset(c.lab.capacity);
            c.life.add(2);
            c.sounds |= Vitality::Mend;
            store(m);
        } else if (d.kind == Relic) {
            flags |= Feather;
            if (c.lab.capacity < Vitality::slots)
                ++c.lab.capacity;
            c.life.reset(c.lab.capacity);
            c.sounds |= Vitality::Mend;
            store(m);
        } else if (d.kind == Font) {
            if (c.life.energy < Vitality::capacity) {
                c.life.add(6);
                c.sounds |= Vitality::Gather;
            }
        } else if (d.kind == Seal && !(flags & key(m.site))) {
            if (m.site == Vigil || m.site == Garden) {
                flags |= key(m.site);
                store(m);
                c.sounds |= Guardian::Toll;
            }
        } else if (d.kind != Throne || !(flags & Victory)) {
            if (d.kind == Hidden && !(flags & Discovered)) {
                flags |= Discovered;
                store(m);
            }
            travel(d.target, d.spawn, d.height);
            c.sounds |= Guardian::Toll;
        }
    }
};
