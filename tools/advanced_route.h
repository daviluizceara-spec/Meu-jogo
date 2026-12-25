#pragma once
#include "../combat.h"
// Frame numbers at 60 Hz. All motion, contacts and reactions come from the simulator.
inline Input advancedRoute(int k, Settings &lab, Cut &cut) {
    float axis = k >= 49 && k < 144                               ? -1
                 : k >= 144 && k < 211                            ? 1
                 : k >= 267 && k < 311                            ? 1
                 : k >= 385 && k < 464                            ? 1
                 : (k >= 490 && k < 533) || (k >= 554 && k < 577) ? -1
                 : k >= 577 && k < 615                            ? 1
                                                                  : 0;
    bool jump = (k >= 73 && k < 110) || (k >= 144 && k < 171) || (k >= 285 && k < 319) ||
                (k >= 389 && k < 428) || (k >= 577 && k < 604);
    bool dash = k == 53 || k == 169 || k == 305 || k == 406 || k == 598 || k == 694;
    bool hurt = k == 240 || k == 418 || k == 734;
    cut = k == 18 || k == 347 || k == 493 || k == 197 ? Cut::Across : Cut::None;
    lab.open = k >= 641 && k < 760;
    if (k >= 645 && k < 680 && k % 8 == 0)
        lab.cursor++;
    if (k == 687)
        lab.change(1);
    return {axis, jump, false, dash, hurt};
}
