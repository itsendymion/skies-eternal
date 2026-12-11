/*
 * RoutePath: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_ROUTE_PATH_H
#define SKIES_ROUTE_PATH_H

#include "guest.h"

typedef struct RoutePath {
    GuestPtr list;
    union { unsigned int count; int count_s32; };
    unsigned short flags_08;
    unsigned short mode;
} RoutePath;

_Static_assert(__builtin_offsetof(RoutePath, list) == 0x0, "RoutePath +0x0");
_Static_assert(__builtin_offsetof(RoutePath, count) == 0x4, "RoutePath +0x4");
_Static_assert(__builtin_offsetof(RoutePath, flags_08) == 0x8, "RoutePath +0x8");
_Static_assert(__builtin_offsetof(RoutePath, mode) == 0xA, "RoutePath +0xA");

#endif
