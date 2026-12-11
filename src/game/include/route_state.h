/*
 * RouteState: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_ROUTE_STATE_H
#define SKIES_ROUTE_STATE_H

typedef struct RouteState {
    int map_00;
    int route_id;
    signed char area_08;
    unsigned char tail_09[0xB];
} RouteState;

_Static_assert(__builtin_offsetof(RouteState, map_00) == 0x0, "RouteState +0x0");
_Static_assert(__builtin_offsetof(RouteState, route_id) == 0x4, "RouteState +0x4");
_Static_assert(__builtin_offsetof(RouteState, area_08) == 0x8, "RouteState +0x8");

#endif
