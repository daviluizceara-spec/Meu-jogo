#pragma once
#include "../combat.h"
inline Input duelRoute(int k, Cut &attack) {
    Input cmd{};
    if ((k >= 100 && k < 145) || (k >= 223 && k < 236))
        cmd.axis = 1;
    if (k == 227)
        attack = Cut::Across;
    cmd.jump = k >= 270 && k < 303;
    if (k >= 284 && k < 297)
        cmd.axis = 1;
    if (k == 312)
        attack = Cut::Down;
    if (k == 351) {
        cmd.axis = -1;
        cmd.dash = true;
    }
    if (k >= 390 && k < 407)
        cmd.axis = 1;
    if (k == 399)
        attack = Cut::Across;
    if (k >= 433 && k < 449) {
        cmd.jump = true;
        cmd.axis = 1;
    }
    if (k == 442)
        attack = Cut::Across;
    return cmd;
}
