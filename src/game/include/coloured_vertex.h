/*
 * ColouredVertex: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_COLOURED_VERTEX_H
#define SKIES_COLOURED_VERTEX_H

#include "vec3f.h"

typedef struct ColouredVertex {
    Vec3f position;
    unsigned int color;
} ColouredVertex;

_Static_assert(__builtin_offsetof(ColouredVertex, position) == 0x0, "ColouredVertex +0x0");
_Static_assert(__builtin_offsetof(ColouredVertex, color) == 0xC, "ColouredVertex +0xC");

#endif
