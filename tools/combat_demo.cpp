#include "../room.h"
#include "../sound.h"
#include <cassert>
#include "advanced_route.h"
#include "survival_route.h"
#include "pair_route.h"
#include "boss_route.h"
#include <ctime>
unsigned fb[width * height];
int main(int argc, char **argv) {
    bool advanced = argc > 1 && !strcmp(argv[1], "advanced");
    bool survival = argc > 1 && !strcmp(argv[1], "survival");
    bool pair = argc > 1 && !strcmp(argv[1], "pair");
    bool boss = argc > 1 && !strcmp(argv[1], "boss");
    bool duel = boss || pair || survival || (argc > 1 && !strcmp(argv[1], "duel"));
    bool render = argc > (advanced || duel ? 2 : 1);
    Room room;
    assert(room.init("assets/motion.bin"));
    Sound sound;
    assert(sound.load());
    Motion m;
    Combat c;
    if (boss)
        c.startBoss(m);
    else if (duel)
        c.restart(m, true, pair);

    FILE *audio = render ? fopen("build/combat.pcm", "wb") : nullptr;
    if (render && !audio)
        return 1;
    int aftermath = 0, drawn = 0;
    std::clock_t cpu = 0;
    for (int k = 0; k < (boss       ? 5000
                         : pair     ? pairFrames
                         : survival ? 766
                         : duel     ? 678
                         : advanced ? 794
                                    : 738);
         ++k) {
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
            in = boss       ? bossRoute(c, m, cut)
                 : pair     ? pairRoute(k, cut)
                 : survival ? survivalRoute(k, cut)
                            : duelRoute(k, cut);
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
            auto state = c.boss.state;
            int hp = c.boss.hp, hearts = c.life.hp;
            c.step(m, in, s ? Cut::None : cut);
            if (boss && (state != c.boss.state || hp != c.boss.hp || hearts != c.life.hp)) {
                const char *states[] = {"Arrival", "Stalk",    "Tell", "Strike",
                                        "Rest",    "Fracture", "Fall", "Gone"};
                const char *moves[] = {"Rush", "Reap", "Vault", "Spires"};
                auto &b = c.boss;
                fprintf(stderr, "%d %s phase=%d move=%s boss=%d player=%d\n", k, states[b.state],
                        b.second + 1, moves[b.move], b.hp, c.life.hp);
            }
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
            auto start = std::clock();
            room.draw(fb, m, &c);
            cpu += std::clock() - start;
            ++drawn;
            fwrite(fb, 4, width * height, stdout);
        }
        if (boss && c.boss.state == Guardian::Gone && ++aftermath >= 60)
            break;
        if (k % 60 == 0)
            fprintf(stderr, "%d pos %.0f %.0f\n", k, m.x, m.y);
    }
    if (!duel)
        for (auto t : c.targets)
            fprintf(stderr, "gong %.0f: %d\n", t.x, t.hits);
    if (audio)
        fclose(audio);
    if (drawn)
        fprintf(stderr, "%d frames, %.3f ms CPU/frame (Room::draw)\n", drawn,
                1000. * cpu / CLOCKS_PER_SEC / drawn);
    if (boss)
        assert(c.boss.state == Guardian::Gone && c.life.alive());
    else if (duel)
        assert(c.cleared() && c.life.alive());
    if (!duel)
        for (auto t : c.targets)
            assert(t.hits > 0);
}
