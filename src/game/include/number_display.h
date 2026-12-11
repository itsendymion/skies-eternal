/*
 * NumberDisplay: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_NUMBER_DISPLAY_H
#define SKIES_NUMBER_DISPLAY_H

typedef struct NumberDisplay {
    short x_00;
    short y_02;
    int value_04;
    float scale;
    float zero;
    unsigned int color;
} NumberDisplay;

_Static_assert(__builtin_offsetof(NumberDisplay, x_00) == 0x0, "NumberDisplay +0x0");
_Static_assert(__builtin_offsetof(NumberDisplay, y_02) == 0x2, "NumberDisplay +0x2");
_Static_assert(__builtin_offsetof(NumberDisplay, value_04) == 0x4, "NumberDisplay +0x4");
_Static_assert(__builtin_offsetof(NumberDisplay, scale) == 0x8, "NumberDisplay +0x8");
_Static_assert(__builtin_offsetof(NumberDisplay, zero) == 0xC, "NumberDisplay +0xC");
_Static_assert(__builtin_offsetof(NumberDisplay, color) == 0x10, "NumberDisplay +0x10");

#endif
