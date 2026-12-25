#pragma once
#include "../combat.h"
inline Input duelRoute(int k, Cut &attack) {
    Input cmd{};
    if ((k >= 100 && k < 145) || (k >= 223 && k < 234))
        cmd.axis = 1;
    if (k == 234)
        attack = Cut::Across;
    cmd.jump = k >= 270 && k < 303;
    if (k >= 284 && k < 297)
        cmd.axis = 1;
    if (k == 312)
        attack = Cut::Down;
    if (k >= 341 && k < 372)
        cmd.jump = true;
    if (k >= 434 && k < 441)
        cmd.axis = 1;
    if (k == 442)
        attack = Cut::Up;
    if (k >= 487 && k < 510) {
        cmd.axis = 1;
        cmd.dash = k == 487;
    }
    if (k >= 530 && k < 546) {
        cmd.axis = -1;
        cmd.jump = k >= 542;
    }
    if (k == 543)
        attack = Cut::Across;
    return cmd;
}
