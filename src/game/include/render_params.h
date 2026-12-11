/*
 * RenderParams: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_RENDER_PARAMS_H
#define SKIES_RENDER_PARAMS_H

typedef struct RenderParams {
    float width;
    float height;
    union { short index_08; unsigned short index_08_u16; };
    unsigned char pad_0A[0x2];
    int color_scale_0C;
    int color_mode_10;
    unsigned char color[4];
    union { short offset_x; unsigned short offset_x_u16; };
    union { short offset_y; unsigned short offset_y_u16; };
    unsigned char pad_1C[0x4];
    void *texture_1C_20;
} RenderParams;

_Static_assert(__builtin_offsetof(RenderParams, width) == 0x0, "RenderParams +0x0");
_Static_assert(__builtin_offsetof(RenderParams, height) == 0x4, "RenderParams +0x4");
_Static_assert(__builtin_offsetof(RenderParams, index_08) == 0x8, "RenderParams +0x8");
_Static_assert(__builtin_offsetof(RenderParams, color_scale_0C) == 0xC, "RenderParams +0xC");
_Static_assert(__builtin_offsetof(RenderParams, color_mode_10) == 0x10, "RenderParams +0x10");
_Static_assert(__builtin_offsetof(RenderParams, color) == 0x14, "RenderParams +0x14");
_Static_assert(__builtin_offsetof(RenderParams, offset_x) == 0x18, "RenderParams +0x18");
_Static_assert(__builtin_offsetof(RenderParams, offset_y) == 0x1A, "RenderParams +0x1A");
_Static_assert(__builtin_offsetof(RenderParams, texture_1C_20) == 0x20, "RenderParams +0x20");

#endif
