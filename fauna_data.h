#pragma once
// Generated from the 1.5 and 1.6 manifests.
namespace Fauna {
constexpr Clip casco_de_vertente_idle{{{0, 38, false}, {1, 70, false}, {0, 108, false}, {2, 139, false}}, 4, true};
constexpr Clip casco_de_vertente_alert{{{0, 11, false}, {3, 31, false}}, 2, false};
constexpr Clip casco_de_vertente_walk{{{4, 14, true}, {5, 29, false}, {6, 43, true}, {7, 58, false}}, 4, true};
constexpr Clip casco_de_vertente_windup{{{8, 20, false}, {9, 50, false}}, 2, false};
constexpr Clip casco_de_vertente_attack{{{10, 14, false}}, 1, false};
constexpr Clip casco_de_vertente_recovery{{{11, 18, false}, {1, 35, false}, {0, 49, false}}, 3, false};
constexpr Clip casco_de_vertente_hurt{{{12, 12, false}, {13, 24, false}}, 2, false};
constexpr Clip casco_de_vertente_defeat{{{14, 23, false}, {15, 52, false}}, 2, false};
constexpr Clip saltador_idle{{{16, 36, false}, {17, 65, false}, {16, 101, false}}, 3, true};
constexpr Clip saltador_alert{{{18, 20, false}}, 1, false};
constexpr Clip saltador_run{{{20, 11, true}, {21, 22, false}, {22, 33, true}, {23, 43, false}}, 4, true};
constexpr Clip saltador_windup{{{19, 17, false}, {24, 46, false}}, 2, false};
constexpr Clip saltador_launch{{{25, 12, false}}, 1, false};
constexpr Clip saltador_lunge{{{26, 14, false}}, 1, false};
constexpr Clip saltador_land{{{27, 16, false}, {19, 29, false}, {16, 44, false}}, 3, false};
constexpr Clip saltador_hurt{{{28, 12, false}, {29, 24, false}}, 2, false};
constexpr Clip saltador_defeat{{{30, 22, false}, {31, 55, false}}, 2, false};
constexpr Clip esporideo_idle{{{32, 36, false}, {33, 68, false}, {32, 104, false}, {34, 137, false}}, 4, true};
constexpr Clip esporideo_alert{{{35, 23, false}}, 1, false};
constexpr Clip esporideo_crawl{{{36, 20, true}, {37, 41, false}, {38, 61, true}, {39, 82, false}}, 4, true};
constexpr Clip esporideo_windup{{{40, 30, false}, {41, 68, false}}, 2, false};
constexpr Clip esporideo_shoot{{{42, 13, false}}, 1, false};
constexpr Clip esporideo_recoil{{{43, 20, false}, {33, 41, false}, {32, 62, false}}, 3, false};
constexpr Clip esporideo_hurt{{{44, 13, false}, {45, 26, false}}, 2, false};
constexpr Clip esporideo_defeat{{{46, 24, false}, {47, 58, false}}, 2, false};
enum ImageId { seed=48, seed_trail=49, pollen_burst=50, pollen_ring=51, ImageCount };
enum SoundId { snd_casco_step_a, snd_casco_step_b, snd_casco_alert_gravel, snd_casco_forelimb_swing, snd_casco_shell_hurt, snd_casco_collapse, snd_saltador_step, snd_saltador_windup, snd_saltador_launch, snd_saltador_land, snd_saltador_hurt, snd_saltador_defeat, snd_esporideo_root_step, snd_esporideo_windup, snd_esporideo_seed_release, snd_esporideo_seed_impact, snd_esporideo_hurt, snd_esporideo_defeat, SoundCount };
}
