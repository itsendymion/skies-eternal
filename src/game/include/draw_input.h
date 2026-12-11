/*
 * DrawInput: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_DRAW_INPUT_H
#define SKIES_DRAW_INPUT_H

#include "guest.h"

typedef struct DrawInput {
    float width;
    float height;
    union { unsigned short index; short index_s16; };
    unsigned short mode;
    int additive_0C;
    int color_mode;
    unsigned char color[4];
    short spin_x_18;
    short spin_y_1A;
    GuestPtr texture;
} DrawInput;

_Static_assert(__builtin_offsetof(DrawInput, width) == 0x0, "DrawInput +0x0");
_Static_assert(__builtin_offsetof(DrawInput, height) == 0x4, "DrawInput +0x4");
_Static_assert(__builtin_offsetof(DrawInput, index) == 0x8, "DrawInput +0x8");
_Static_assert(__builtin_offsetof(DrawInput, mode) == 0xA, "DrawInput +0xA");
_Static_assert(__builtin_offsetof(DrawInput, additive_0C) == 0xC, "DrawInput +0xC");
_Static_assert(__builtin_offsetof(DrawInput, color_mode) == 0x10, "DrawInput +0x10");
_Static_assert(__builtin_offsetof(DrawInput, color) == 0x14, "DrawInput +0x14");
_Static_assert(__builtin_offsetof(DrawInput, spin_x_18) == 0x18, "DrawInput +0x18");
_Static_assert(__builtin_offsetof(DrawInput, spin_y_1A) == 0x1A, "DrawInput +0x1A");
_Static_assert(__builtin_offsetof(DrawInput, texture) == 0x1C, "DrawInput +0x1C");

#endif
