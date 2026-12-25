#pragma once
constexpr unsigned displaysPerSecond = 60;
constexpr unsigned frames = 5 * displaysPerSecond / 2;
constexpr unsigned frameAt(unsigned long long tick) {
    return tick % frames;
}
static_assert(frameAt(0)==0 && frameAt(149)==149 && frameAt(150)==0 && frameAt(301)==1, "Idle cycle");
