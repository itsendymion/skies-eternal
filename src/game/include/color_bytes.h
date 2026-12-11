/*
 * ColorBytes: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_COLOR_BYTES_H
#define SKIES_COLOR_BYTES_H

typedef struct ColorBytes {
    unsigned char alpha;
    unsigned char red;
    unsigned char green;
    unsigned char blue;
} ColorBytes;

_Static_assert(__builtin_offsetof(ColorBytes, alpha) == 0x0, "ColorBytes +0x0");
_Static_assert(__builtin_offsetof(ColorBytes, red) == 0x1, "ColorBytes +0x1");
_Static_assert(__builtin_offsetof(ColorBytes, green) == 0x2, "ColorBytes +0x2");
_Static_assert(__builtin_offsetof(ColorBytes, blue) == 0x3, "ColorBytes +0x3");

#endif
