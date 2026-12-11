/*
 * RouteBackref: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_ROUTE_BACKREF_H
#define SKIES_ROUTE_BACKREF_H

typedef struct RouteBackref {
    unsigned char pad_00[0x10];
    unsigned int spec;
} RouteBackref;

_Static_assert(__builtin_offsetof(RouteBackref, spec) == 0x10, "RouteBackref +0x10");

#endif
