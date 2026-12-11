/*
 * FadeLayerCurrent: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FADE_LAYER_CURRENT_H
#define SKIES_FADE_LAYER_CURRENT_H

#include "guest.h"

typedef struct FadeLayerCurrent {
    signed char flag_00;
    signed char mode;
    signed char enabled;
    signed char kind;
    short level;
    short ready;
    unsigned int word_08;
    unsigned int word_0C;
    unsigned int color;
    unsigned int word_14;
    union { float height; unsigned int height_u32; };
    union { float start; unsigned int start_u32; };
    union { float width; unsigned int width_u32; };
    union { float end; unsigned int end_u32; };
    unsigned short target;
    unsigned short secondary_id;
    GuestPtr primary_2C;
    GuestPtr container_30;
    GuestPtr secondary_owner_34;
    GuestPtr primary_owner_38;
    union { int generation_3C; unsigned int generation_3C_u32; };
} FadeLayerCurrent;

_Static_assert(__builtin_offsetof(FadeLayerCurrent, flag_00) == 0x0, "FadeLayerCurrent +0x0");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, mode) == 0x1, "FadeLayerCurrent +0x1");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, enabled) == 0x2, "FadeLayerCurrent +0x2");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, kind) == 0x3, "FadeLayerCurrent +0x3");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, level) == 0x4, "FadeLayerCurrent +0x4");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, ready) == 0x6, "FadeLayerCurrent +0x6");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, word_08) == 0x8, "FadeLayerCurrent +0x8");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, word_0C) == 0xC, "FadeLayerCurrent +0xC");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, color) == 0x10, "FadeLayerCurrent +0x10");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, word_14) == 0x14, "FadeLayerCurrent +0x14");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, height) == 0x18, "FadeLayerCurrent +0x18");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, start) == 0x1C, "FadeLayerCurrent +0x1C");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, width) == 0x20, "FadeLayerCurrent +0x20");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, end) == 0x24, "FadeLayerCurrent +0x24");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, target) == 0x28, "FadeLayerCurrent +0x28");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, secondary_id) == 0x2A, "FadeLayerCurrent +0x2A");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, primary_2C) == 0x2C, "FadeLayerCurrent +0x2C");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, container_30) == 0x30, "FadeLayerCurrent +0x30");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, secondary_owner_34) == 0x34, "FadeLayerCurrent +0x34");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, primary_owner_38) == 0x38, "FadeLayerCurrent +0x38");
_Static_assert(__builtin_offsetof(FadeLayerCurrent, generation_3C) == 0x3C, "FadeLayerCurrent +0x3C");

#endif
