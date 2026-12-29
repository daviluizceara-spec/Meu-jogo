#pragma once
#include "ink.h"
struct NacarArt {
    Piece parts[6];
    bool load() {
#ifdef PS4
        Data file("/app0/assets/nacar.bin");
#else
        Data file("assets/nacar.bin");
#endif
        for (auto &part : parts)
            if (!part.read(file))
                return false;
        return true;
    }
    void draw(Ink &ink, const Nacar &n, bool debug) {
        if (n.phase == Nacar::Gone)
            return;
        int x = int(n.x) - ink.cx, y = int(n.y) - ink.cy;
        float wind = n.gather(), jet = n.reach(), beat = n.beat, tilt = n.tilt();
        float death = n.phase == Nacar::Shatter ? n.progress(84) : 0;
        float burst = Motion::ease((death - .15f) / .65f);
        float pulse = sinf(beat) + .23f * sinf(2 * beat - .5f);
        auto paint = [&](int index, Point2 pos, float angle, int px, int py, float scale, float span,
                         int flip, int shade = 256) {
            auto &part = parts[index];
            part.zoom = ink.zoom * scale;
            part.span = span;
            part.dissolve = burst;
            part.opacity = int(256 * (1 - burst));
            part.light =
                (n.phase == Nacar::Wound || n.phase == Nacar::Shatter) ? int(188 * (1 - n.progress(16))) : 0;
            Joint bone(angle, {float(px), float(py)},
                       {flip * (pos.x - ink.cx) / scale, (pos.y - ink.cy) / scale});
            part.paint<false>(ink.buf, bone, flip, 0, 320, shade);
        };
        if (jet > 0) {
            // Curved pressure wakes taper behind the jet and leave the tip readable.
            for (int s = -1; s <= 1; s += 2) {
                int X = x, Y = y;
                for (int i = 0; i < 34; i++) {
                    float t = i / 33.f;
                    int a = x - int(n.face * (36 + 231 * t) * jet);
                    int b = y + s * int((39 + 28 * sinf(pi * t)) * (1 - .48f * t)) +
                            int(t * 15 * sinf(beat + 4 * t));
                    if (i)
                        ink.line(X, Y, a, b, i < 17 ? 0x8fffee : 0x58cee8, int(181 * jet * (1 - t)),
                                 i < 17 ? 2 : 1);
                    if (i % 9 == 3)
                        ink.diamond(a, b + s * 13, 9, 3, 0xe1fffd, int(214 * jet));
                    X = a;
                    Y = b;
                }
            }
        }
        // Fold the streamers as the bell skims the floor.
        float drape = limit((n.base + 890 - n.y) / 249.f, .4f, 1);

        float sweep = limit(.85f * n.flow + jet * .89f - .15f * wind - .28f * n.sail(), -1.32f, 1.46f);
        for (int s = -1; s <= 1; s += 2) {
            float sway = s * (.33f + .20f * cosf(beat - .7f) + .52f * wind + death);
            paint(5, n.at(s * 34, 39), tilt + sweep - sway, 85, 26, .72f * drape, 1, n.face, 208);
            paint(3, n.at(s * 41, 24), tilt + sweep * .90f - sway * .54f + .13f * sinf(beat - 1.4f), 153, 49,
                  .62f * drape, 1, -s * n.face, s == 1 ? 213 : 166);
        }
        paint(3, n.at(0, 29), tilt + sweep + .23f * sinf(beat - 1.3f), 152, 43, .76f * drape, .8f, n.face);
        paint(5, n.at(1, 43), tilt + sweep + .18f * sinf(beat - 1.9f), 85, 26, .79f * drape, 1, n.face);
        for (int s = -1; s <= 1; s += 2) {
            float flap = .46f * pulse - .13f + .81f * wind + .98f * jet - .6f * n.hurtPose() - .22f * n.sail();
            paint(2, n.at(s * 56, -18), flap + tilt * s, 45, 148, .55f, 1 - .28f * wind, s * n.face,
                  s == 1 ? 242 : 194);
        }
        float width = 1 + .057f * pulse + .14f * wind - .17f * jet;
        paint(0, {n.x, n.y}, tilt, 160, 160, .82f, width, n.face);
        auto eye = n.at(5 + 6 * sinf(beat * .55f), 8);
        float blink = Motion::ease((cosf(n.time * 2.9f) - .965f) / .035f);
        paint(1, eye, tilt, 161, 161, .69f, 1 - .71f * wind - .61f * blink * (1 - wind), n.face);
        if (jet > 0)
            paint(4, {n.x + n.face * 40, n.y + 12}, 0, 62, 74, .67f, jet, n.face);
        int u = int(eye.x) - ink.cx, w = int(eye.y) - ink.cy;
        for (int r = 4; r > 0; r--)
            ink.disc(u, w, r * 15, 0x57fff6, int((9 + 25 * wind) * (1 - burst)));
        if (n.phase == Nacar::Prime) {
            // Draw the lock at the committed height, clear of the player.
            int aim = int(n.goalY) - ink.cy + 12;
            for (int i = 0; i < 10; i++) {
                float t = fmodf(i * .1f + n.age / 25.f, 1.f);
                int a = x + n.face * int(83 + (1 - t) * 164);
                ink.diamond(a, aim + int((1 - t) * 23 * sinf(i * 2.4f)), 7, 3, 0x8bfffc,
                            int(224 * sinf(pi * t)));
            }
            ink.diamond(x + n.face * 88, aim, int(96 * wind), 5, 0x80faff, int(236 * wind));
            ink.diamond(x + n.face * 88, aim, 5, int(34 * wind), 0xfffee4, int(251 * wind));
        }
        if (n.phase == Nacar::Shatter || n.phase == Nacar::Wound) {
            float t = n.phase == Nacar::Shatter ? n.progress(118) : n.progress(31);
            int count = n.phase == Nacar::Shatter ? 43 : 9;
            for (int i = 0; i < count; i++) {
                float ang = i * 2.4f + .78f * t, rad = (31 + i % 7 * 36) * sqrtf(t);
                int X = x + int(rad * cosf(ang)), Y = y + int(rad * sinf(ang) - t * t * 185);
                int a = int(221 * sinf(pi * sqrtf(t)));
                ink.disc(X, Y, 6 + i % 11, 0x81fff1, a, 2);
                ink.diamond(X - 3, Y - 4, 3, 4, 0xfffadb, a);
            }
        }
        if (debug && n.alive()) {
            for (int i = 0; i < 3; i++) {
                auto d = n.body(i);
                ink.disc(int(d.center.x) - ink.cx, int(d.center.y) - ink.cy, int(d.radius), 0x79fff2, 256, 2);
            }
            if (n.dangerous())
                ink.line(int(n.edge(0).x) - ink.cx, y + 12, int(n.edge(2).x) - ink.cx, y + 12, 0xff3a66, 161,
                         9);
        }
    }
};
