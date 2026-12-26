#pragma once
#include "../combat.h"
constexpr int pairFrames = 954;
inline Input pairRoute(int k, Cut &cut) {
    Input in{};
    if (k >= 130 && k < 150)
        in.axis = -1;
    if (k == 138)
        cut = Cut::Across;
    if (k >= 166 && k < 207)
        in.axis = 1;
    if (k >= 221 && k < 253)
        in.jump = true;
    if (k == 254)
        cut = Cut::Down;
    if (k == 131)
        in.dash = true;
    if (k >= 297 && k < 327)
        in.jump = true;
    if (k >= 303 && k < 316)
        in.axis = 1;
    if (k == 329)
        cut = Cut::Down;
    if (k >= 381 && k < 389)
        in.axis = -1;
    if (k == 397)
        cut = Cut::Across;
    if (k >= 485 && k < 528)
        in.heal = true;
    if (k >= 532 && k < 563)
        in.jump = true;
    if (k >= 538 && k < 546)
        in.axis = 1;
    if (k == 561)
        cut = Cut::Down;
    if (k >= 598 && k < 628)
        in.jump = true;
    if (k >= 677 && k < 697) {
        in.axis = 1;
        in.dash = k == 677;
    }
    if (k >= 710 && k < 723)
        in.axis = -1;
    if (k == 723)
        cut = Cut::Up;
    if (k >= 803 && k < 833)
        in.jump = true;
    if (k >= 805 && k < 818)
        in.axis = -1;
    if (k == 822)
        cut = Cut::Across;
    return in;
}
