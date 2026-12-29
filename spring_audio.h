#pragma once
#include "journey.h"
#include <stdlib.h>
#include <string.h>

// Only the Spring uses this bank. All decoded data is owned by the mixer before
// SDL starts; the callback performs no loading, allocation or game-state reads.
struct SpringAudio {
    static constexpr int rate = 48000;
    enum Clip {
        Theme,
        Cave,
        Water,
        Limestone,
        Shale,
        Wood,
        Land,
        Slash,
        Hit,
        Stone,
        Flying,
        Rest,
        Ferry,
        Winch,
        Pickup,
        Count
    };
    struct Levels {
        float music = .135f, cave = .46f, water = .91f, feet = .66f, combat = .64f, objects = .70f;
    } levels;
    struct Wave {
        int16_t *pcm = nullptr;
        int frames = 0;
        ~Wave() { free(pcm); }
        bool read(const char *name) {
            char path[160];
#ifdef PS4
            snprintf(path, sizeof path, "/app0/audio/nascente/%s.wav", name);
#else
            snprintf(path, sizeof path, "audio/nascente/%s.wav", name);
#endif
            Data in(path);
            // This bank is strictly canonical RIFF PCM16 stereo at 48 kHz.
            unsigned char h[44];
            static const unsigned char fmt[] = {16, 0, 0, 0,   1, 0, 2, 0, 128, 187,
                                                0,  0, 0, 238, 2, 0, 4, 0, 16,  0};
            if (!in.read(h, 44) || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVEfmt ", 8) ||
                memcmp(h + 16, fmt, sizeof fmt) || memcmp(h + 36, "data", 4))
                return false;
            unsigned bytes, riff;
            memcpy(&bytes, h + 40, 4);
            memcpy(&riff, h + 4, 4);
            if (bytes < rate / 2 || bytes > rate * 4 * 120 || bytes % 4 || riff != bytes + 36)
                return false;
            frames = bytes / 4;
            pcm = (int16_t *)malloc(bytes);
            return pcm && in.read(pcm, bytes);
        }
        // A short overlap on the two uncorrelated backgrounds. Continue at
        // 'lap', where the beginning of the next turn has already been heard.
        void splice(int lap) {
            for (int i = 0; i < lap; i++) {
                float theta = .5f * pi * i / (lap - 1);
                for (int s = 0; s < 2; s++) {
                    auto &last = pcm[(frames - lap + i) * 2 + s];
                    last = int16_t(limit(last * cosf(theta) + pcm[2 * i + s] * sinf(theta), -32768, 32767));
                }
            }
        }
    } bank[Count];
    bool ready = false;
    bool load() {
        static const char *names[] = {"musica/nascente_tema_loop",
                                      "ambiente/caverna_loop",
                                      "ambiente/agua_loop",
                                      "efeitos/passo_calcario",
                                      "efeitos/passo_xisto_molhado",
                                      "efeitos/passo_madeira",
                                      "efeitos/aterrissagem",
                                      "efeitos/ataque_ar",
                                      "efeitos/impacto",
                                      "efeitos/inimigo_pedra",
                                      "efeitos/inimigo_voador",
                                      "efeitos/descanso",
                                      "efeitos/balsa",
                                      "efeitos/guincho",
                                      "efeitos/coleta"};
        static_assert(sizeof names / sizeof *names == Count, "bank");
        for (int i = 0; i < Count; i++)
            if (!bank[i].read(names[i]))
                return false;
        if (bank[Theme].frames < rate * 3 || bank[Cave].frames < rate || bank[Water].frames < rate)
            return false;
        bank[Cave].splice(caveLap);
        bank[Water].splice(waterLap);
        ready = true;
        return true;
    }
    static constexpr int caveLap = 5760, waterLap = 2880;
    struct Voice {
        Clip clip;
        int cursor, end, fade;
        float l, r, tone, lastL, lastR;
    } voices[16]{};
    int next = 0, landings = 0, previousFlags = 0;
    bool active = false, planted[2]{}, resting = false, traveling = false;
    float x = 0, y = 0, master = 0, desired = 0, room = 0, depth = 0, waterL = 0, waterR = 0, targetL = 0,
          targetR = 0;
    float score = 0, quiet = 1;
    int cave = 0, water = 0, theme = 0, pause = 0, accent = 0;
    static constexpr int tail = rate * 2, gap = rate * 18;
    static void position(float dx, float dy, float reach, float &l, float &r) {
        float distance = sqrtf(dx * dx + dy * dy);
        float gain = Motion::ease(limit(1 - distance / reach, 0, 1));
        float pan = limit(dx / 780.f, -.88f, .88f);
        l = gain * sqrtf(1 - pan);
        r = gain * sqrtf(1 + pan);
    }
    void play(Clip id, float gain, float sx, float sy, int ms = 0, float tone = 1) {
        if (!ready || !desired)
            return;
        float l, r;
        position(sx - x, sy - y, 1850, l, r);
        if (l + r < .001f)
            return;
        int n = bank[id].frames;
        if (ms && ms * 48 < n)
            n = ms * 48;
        int fade = ms ? n / 3 : 960;
        if (id == Stone)
            fade = 4800;
        if (id == Ferry)
            fade = 1440;
        // Let active tails finish instead of cutting them off under rapid input.
        for (int j = 0; j < 16; j++) {
            auto &v = voices[(next + j) % 16];
            if (v.cursor < v.end)
                continue;
            v = {id, 0, n, fade, gain * l, gain * r, tone, 0, 0};
            next = (next + j + 1) % 16;
            return;
        }
    }
    static Clip surface(float foot, float ground) {
        auto &level = Ruins::level(Ruins::Spring);
        for (auto kind : {Ruins::Dock, Ruins::Lift}) {
            auto p = level.find(kind);
            if (p && fabsf(ground - p->y) < 1 && fabsf(foot - p->x) < 174)
                return Wood;
        }
        return ground >= 1856 ? Shale : Limestone;
    }
    void step(float foot, float ground, int side, float strength) {
        auto id = surface(foot, ground);
        float balance = id == Limestone ? .76f : id == Shale ? .88f : 1.08f;
        play(id, levels.feet * strength * balance * (side ? .94f : 1.f), foot, ground,
             id == Limestone ? 210 : 245, .46f + .27f * strength + .12f * side);
    }
    void update(const Motion &m, const Combat &c, const Journey &j) {
        if (!ready)
            return;
        desired = limit(c.lab.volume * .01f, 0, 1);
        bool now = m.site == Ruins::Spring && !m.sanctum;
        bool enter = now && !active;
        active = now;
        if (!now) {
            depth = 0;
            return;
        }
        x = m.x;
        y = m.y;
        if (enter) {
            landings = m.landings;
            previousFlags = m.flags;
            resting = traveling = false;
            for (int i = 0; i < 2; i++)
                planted[i] = m.feet[i].planted;
        }
        depth = j.crossing ? 1.f : 1 - .72f * limit(float(j.fade) / Journey::span, 0, 1);
        targetL = targetR = 0;
        auto &level = Ruins::level(Ruins::Spring);
        auto waterAt = [&](Ruins::Feature f, int number, float strength, float reach) {
            if (auto p = level.find(f, number)) {
                float l, r;
                position(p->x - x, p->y - y, reach, l, r);
                targetL += l * strength;
                targetR += r * strength;
            }
        };
        waterAt(Ruins::Hint, 0, .79f, 1340);
        waterAt(Ruins::Exit, 2, 1, 1320);
        waterAt(Ruins::Balcony, 0, .78f, 870);
        bool landed = m.landings > landings;
        if (landed && !j.fade) {
            play(Land, levels.feet * (.52f + .58f * m.force), x, y, 375, .28f + .23f * m.force);
            step(x, y, 0, .45f * m.force);
        }
        landings = m.landings;
        for (int i = 0; i < 2; i++) {
            auto &f = m.feet[i];
            if (!landed && !j.fade && !m.stun && !m.burst && m.grounded && f.planted && !planted[i] &&
                fabsf(m.vx) > 55)
                step(f.plantedX, m.y, i, limit(fabsf(m.vx) / 610, .43f, 1));
            planted[i] = f.planted;
        }
        int mask = c.sounds;
        if (mask & 7)
            play(Slash, levels.combat, x + 100 * m.face, y - 130);
        if (mask & 8) {
            auto clip = c.material == Combat::Pearl ? Flying : c.material == Combat::Armour ? Stone : Hit;
            float pitch = c.material == Combat::Shell ? .87f : c.material == Combat::Pearl ? 1.12f : 1.f;
            play(clip, levels.combat * .86f, c.point.x, c.point.y, 0, pitch);
        }
        if (mask & 16)
            play(Slash, levels.combat * .47f, x, y, 310);
        if (mask & 32 || mask & Vitality::Defeat)
            play(Hit, levels.combat, x, y);
        if (mask & 64)
            step(x, y, 0, .7f);
        if (mask & (Vespera::Call | Vespera::Crush | Vespera::Crack | Vespera::Fade))
            play(Stone, levels.combat, c.foe.x, c.foe.y, 1950);
        if (mask & (Nacar::Call | Nacar::Pierce | Nacar::Burst))
            play(Flying, levels.combat, c.nacar.x, c.nacar.y);
        bool pickup = (m.flags & Ruins::Plume) && !(previousFlags & Ruins::Plume);
        if (j.wait && !resting) {
            play(Rest, levels.objects, x, y);
            accent = rate * 3;
        } else if (pickup) {
            play(Pickup, levels.objects * .68f, x, y, 0, .77f);
            accent = rate * 2;
        } else if (mask & Vitality::Mend)
            play(Rest, levels.objects * .62f, x, y);
        if (j.leaving && !traveling) {
            auto p = j.near(m);
            if (p && p->kind == Ruins::Dock && j.destination == Ruins::Vigil)
                play(Ferry, levels.objects, p->x, p->y);
            if (p && (p->kind == Ruins::Lift || p->kind == Ruins::Balcony) && j.destination == Ruins::Spring)
                play(Winch, levels.objects, p->x, p->y);
        }
        resting = j.wait != 0;
        traveling = j.leaving;
        previousFlags = m.flags;
    }
    static float smooth(float a, float b, float k) { return fabsf(a - b) < .00001f ? b : a + (b - a) * k; }
    void mix(float &left, float &right,float scoreLevel=1,float fx=1) {
        if (!ready)
            return;
        master = smooth(master, desired, .003f);
        room = smooth(room, depth, .00016f);
        if (room > 0) {
            waterL = smooth(waterL, targetL, .00032f);
            waterR = smooth(waterR, targetR, .00032f);
            // A breath of silence in the interlude only away from running water.
            bool hush = pause > rate * 6 && pause < rate * 10 && targetL + targetR < .18f;
            quiet = smooth(quiet, hush ? 0.f : 1.f, .00009f);
            float base = levels.cave * quiet * fx;
            float wet = levels.water * quiet * fx;
            // Let the delivered theme ring through its own seam, then leave
            // an interval for water and cave alone. No pitch or tempo change.
            if (pause) {
                if (!--pause)
                    theme = tail;
            } else {
                float envelope;
                if (theme >= bank[Theme].frames)
                    envelope = 1 - float(theme - bank[Theme].frames) / tail;
                else
                    envelope = limit(float(theme) / rate, 0, 1);
                int k = theme % bank[Theme].frames;
                if (accent)
                    envelope *= .22f;
                score = smooth(score, envelope, .00012f);
                float gain = levels.music * score * scoreLevel;
                left += bank[Theme].pcm[k * 2] * gain;
                right += bank[Theme].pcm[k * 2 + 1] * gain;
                if (++theme == bank[Theme].frames + tail) {
                    pause = gap;
                    score = 0;
                    theme = 0;
                }
            }
            left += bank[Cave].pcm[cave * 2] * base + bank[Water].pcm[water * 2] * wet * waterL;
            right += bank[Cave].pcm[cave * 2 + 1] * base + bank[Water].pcm[water * 2 + 1] * wet * waterR;
            if (++cave == bank[Cave].frames)
                cave = caveLap;
            if (++water == bank[Water].frames)
                water = waterLap;
            left *= room;
            right *= room;
        } else if (!active) {
            quiet = 1;
            score = waterL = waterR = 0;
            theme = pause = cave = water = 0;
        }
        if (accent)
            --accent;
        for (auto &v : voices) {
            if (v.cursor >= v.end)
                continue;
            auto p = bank[v.clip].pcm + v.cursor * 2;
            float fade = limit(float(v.end - v.cursor) / v.fade, 0, 1);
            // Round off hard transients, with a brighter tread on stronger contacts.
            v.lastL += (p[0] - v.lastL) * v.tone;
            v.lastR += (p[1] - v.lastR) * v.tone;
            left += v.lastL * v.l * fade * fx;
            right += v.lastR * v.r * fade * fx;
            ++v.cursor;
        }
        left *= master;
        right *= master;
    }
};
