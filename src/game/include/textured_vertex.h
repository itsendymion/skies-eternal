/*
 * TexturedVertex: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_TEXTURED_VERTEX_H
#define SKIES_TEXTURED_VERTEX_H

typedef struct TexturedVertex {
    float x_00;
    float y_04;
    float depth;
    union { float u_0C; unsigned int u_0C_u32; };
    union { float v_10; unsigned int v_10_u32; };
    unsigned int color;
    float field_18;
    float field_1C;
    float field_20;
    float field_24;
    float field_28;
    unsigned int color_2C;
    float field_30;
    float field_34;
    float field_38;
    float field_3C;
    float field_40;
    unsigned int color_44;
    float field_48;
    float field_4C;
    float field_50;
    float field_54;
    float field_58;
    unsigned int color_5C;
} TexturedVertex;

_Static_assert(__builtin_offsetof(TexturedVertex, x_00) == 0x0, "TexturedVertex +0x0");
_Static_assert(__builtin_offsetof(TexturedVertex, y_04) == 0x4, "TexturedVertex +0x4");
_Static_assert(__builtin_offsetof(TexturedVertex, depth) == 0x8, "TexturedVertex +0x8");
_Static_assert(__builtin_offsetof(TexturedVertex, u_0C) == 0xC, "TexturedVertex +0xC");
_Static_assert(__builtin_offsetof(TexturedVertex, v_10) == 0x10, "TexturedVertex +0x10");
_Static_assert(__builtin_offsetof(TexturedVertex, color) == 0x14, "TexturedVertex +0x14");
_Static_assert(__builtin_offsetof(TexturedVertex, field_18) == 0x18, "TexturedVertex +0x18");
_Static_assert(__builtin_offsetof(TexturedVertex, field_1C) == 0x1C, "TexturedVertex +0x1C");
_Static_assert(__builtin_offsetof(TexturedVertex, field_20) == 0x20, "TexturedVertex +0x20");
_Static_assert(__builtin_offsetof(TexturedVertex, field_24) == 0x24, "TexturedVertex +0x24");
_Static_assert(__builtin_offsetof(TexturedVertex, field_28) == 0x28, "TexturedVertex +0x28");
_Static_assert(__builtin_offsetof(TexturedVertex, color_2C) == 0x2C, "TexturedVertex +0x2C");
_Static_assert(__builtin_offsetof(TexturedVertex, field_30) == 0x30, "TexturedVertex +0x30");
_Static_assert(__builtin_offsetof(TexturedVertex, field_34) == 0x34, "TexturedVertex +0x34");
_Static_assert(__builtin_offsetof(TexturedVertex, field_38) == 0x38, "TexturedVertex +0x38");
_Static_assert(__builtin_offsetof(TexturedVertex, field_3C) == 0x3C, "TexturedVertex +0x3C");
_Static_assert(__builtin_offsetof(TexturedVertex, field_40) == 0x40, "TexturedVertex +0x40");
_Static_assert(__builtin_offsetof(TexturedVertex, color_44) == 0x44, "TexturedVertex +0x44");
_Static_assert(__builtin_offsetof(TexturedVertex, field_48) == 0x48, "TexturedVertex +0x48");
_Static_assert(__builtin_offsetof(TexturedVertex, field_4C) == 0x4C, "TexturedVertex +0x4C");
_Static_assert(__builtin_offsetof(TexturedVertex, field_50) == 0x50, "TexturedVertex +0x50");
_Static_assert(__builtin_offsetof(TexturedVertex, field_54) == 0x54, "TexturedVertex +0x54");
_Static_assert(__builtin_offsetof(TexturedVertex, field_58) == 0x58, "TexturedVertex +0x58");
_Static_assert(__builtin_offsetof(TexturedVertex, color_5C) == 0x5C, "TexturedVertex +0x5C");

#endif
