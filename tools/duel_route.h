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
    if (k >= 426 && k < 446) {
        cmd.axis = 1;
        cmd.dash = k == 426;
    }
    if (k >= 459 && k < 472)
        cmd.axis = -1;
    if (k == 472)
        attack = Cut::Up;
    if (k >= 552 && k < 582)
        cmd.jump = true;
    if (k >= 554 && k < 567)
        cmd.axis = -1;
    if (k == 571)
        attack = Cut::Across;
    return cmd;
}
