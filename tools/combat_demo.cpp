#include "../room.h"
#include "../sound.h"
#include <cassert>
#include "advanced_route.h"
#include "survival_route.h"
#include "pair_route.h"
unsigned fb[width * height];
int main(int argc, char **argv) {
    bool advanced = argc > 1 && !strcmp(argv[1], "advanced");
    bool survival = argc > 1 && !strcmp(argv[1], "survival");
    bool pair = argc > 1 && !strcmp(argv[1], "pair");
    bool duel = pair || survival || (argc > 1 && !strcmp(argv[1], "duel"));
    bool render = argc > (advanced || duel ? 2 : 1);
    Room room;
    assert(room.init("assets/motion.bin"));
    Sound sound;
    assert(sound.load());
    Motion m;
    Combat c;
    if (duel)
        c.restart(m, true, pair);
    if (survival || pair)
        c.lab.foeHud = 1;
    FILE *audio = render ? fopen("build/combat.pcm", "wb") : nullptr;
    if (render && !audio)
        return 1;
    for (int k = 0; k < (pair ? pairFrames : survival ? 766 : duel ? 678 : advanced ? 794 : 738); ++k) {
        float dir = k >= 92 && k < 135    ? 1
                    : k >= 198 && k < 257 ? 1
                    : k >= 382 && k < 421 ? 1
                    : k >= 494 && k < 600 ? -1
                                          : 0;
        bool jump =
            (k >= 214 && k < 247) || (k >= 294 && k < 335) || (k >= 384 && k < 423) || (k >= 499 && k < 542);
        Cut cut = Cut::None;
        if (k == 35 || k == 412 || k == 528 || k == 657)
            cut = Cut::Across;
        if (k == 153 || k == 178 || k == 236)
            cut = Cut::Up;
        if (k == 68 || k == 336)
            cut = Cut::Down;
        Input in = {dir, jump, false};
        if (duel) {
            cut = Cut::None;
            in = pair ? pairRoute(k, cut) : survival ? survivalRoute(k, cut) : duelRoute(k, cut);
        } else if (advanced)
            in = advancedRoute(k, c.lab, cut);
        else {
            c.lab.boxes = k >= 590 && k < 708;
            c.lab.open = k >= 606 && k < 714;
            if (k == 618)
                c.lab.change(1);
            if (k == 633) {
                c.lab.cursor = 1;
                c.lab.change(-1);
            }
        }
        for (int s = 0; s < 2; s++) {
            auto last = c.foe.phase;
            auto before = c.nacar.phase;
            int wasWall = m.wall;
            c.step(m, in, s ? Cut::None : cut);
            if (duel && last != c.foe.phase)
                fprintf(stderr, "%d phase=%d hp=%d x=%.1f y=%.1f\n", k, int(c.foe.phase), c.foe.hp, c.foe.x,
                        c.foe.y);
            if (pair && (before != c.nacar.phase || c.sounds))
                fprintf(stderr, "%d nacar=%d hp=%d x=%.1f y=%.1f vespera=%d vida=%d lume=%d\n", k,
                        int(c.nacar.phase), c.nacar.hp, c.nacar.x, c.nacar.y, c.foe.hp, c.life.hp,
                        c.life.energy);
            in.hurt = in.dash = false;
            if (!wasWall && m.wall)
                fprintf(stderr, "%d slide %d\n", k, m.wall);
            if (c.sounds)
                fprintf(stderr, "%d cue %d x%.0f y%.0f %s\n", k, c.sounds, m.x, m.y,
                        m.grounded ? "ground" : "air");
            if (survival && c.sounds)
                fprintf(stderr, "%d vida=%d lume=%d inimigo=%d cura=%d\n", k, c.life.hp, c.life.energy,
                        c.foe.hp, c.life.channel);
            sound.trigger(c.sounds, c.lab.volume);
            c.sounds = 0;
            if (audio) {
                int16_t data[800];
                sound.mixFrames(data, 400);
                fwrite(data, 2, 800, audio);
            }
        }
        if (audio) {
            room.draw(fb, m, &c);
            fwrite(fb, 4, width * height, stdout);
        }
        if (k % 60 == 0)
            fprintf(stderr, "%d pos %.0f %.0f\n", k, m.x, m.y);
    }
    if (!duel)
        for (auto t : c.targets)
            fprintf(stderr, "gong %.0f: %d\n", t.x, t.hits);
    if (audio)
        fclose(audio);
    if (duel)
        assert(c.cleared() && c.life.alive());
    if (!duel)
        for (auto t : c.targets)
            assert(t.hits > 0);
}
