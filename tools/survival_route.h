#pragma once
#include "duel_route.h"
inline Input survivalRoute(int k, Cut &cut) {
    if (k < 341)
        return duelRoute(k, cut);
    Input cmd{};
    cmd.heal = k >= 342 && k < 386;
    if (k >= 384 && k < 404) {
        cmd.dash = k == 384;
        cmd.axis = -1;
    }
    if (k >= 422 && k < 452)
        cmd.jump = true;
    if (k >= 475 && k < 480)
        cmd.axis = 1;
    if (k == 480)
        cut = Cut::Up;
    if (k >= 609 && k < 615)
        cmd.axis = 1;
    if (k == 615)
        cut = Cut::Across;
    if (k >= 647 && k < 693)
        cmd.heal = true;
    return cmd;
}
