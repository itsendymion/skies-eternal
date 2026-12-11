/*
 * RouteCurveKey: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_ROUTE_CURVE_KEY_H
#define SKIES_ROUTE_CURVE_KEY_H

typedef struct RouteCurveKey {
    float frame;
    float value_04;
} RouteCurveKey;

_Static_assert(__builtin_offsetof(RouteCurveKey, frame) == 0x0, "RouteCurveKey +0x0");
_Static_assert(__builtin_offsetof(RouteCurveKey, value_04) == 0x4, "RouteCurveKey +0x4");

#endif
