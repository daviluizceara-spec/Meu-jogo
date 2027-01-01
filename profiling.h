#pragma once
#ifdef TRAV_TRACY
#include <tracy/Tracy.hpp>
#define TRAV_ZONE(label) ZoneScopedN(label)
#define TRAV_FRAME() FrameMark
#else
#define TRAV_ZONE(label) ((void)0)
#define TRAV_FRAME() ((void)0)
#endif
