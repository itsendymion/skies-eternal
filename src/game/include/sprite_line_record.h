/*
 * SpriteLineRecord: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SPRITE_LINE_RECORD_H
#define SKIES_SPRITE_LINE_RECORD_H

typedef struct SpriteLineRecord {
    union { int kind; unsigned int kind_u32; };
    float depth;
    int enabled;
    union { unsigned int color; int color_s32; };
    float x_10[4];
    float y_20[4];
} SpriteLineRecord;

_Static_assert(__builtin_offsetof(SpriteLineRecord, kind) == 0x0, "SpriteLineRecord +0x0");
_Static_assert(__builtin_offsetof(SpriteLineRecord, depth) == 0x4, "SpriteLineRecord +0x4");
_Static_assert(__builtin_offsetof(SpriteLineRecord, enabled) == 0x8, "SpriteLineRecord +0x8");
_Static_assert(__builtin_offsetof(SpriteLineRecord, color) == 0xC, "SpriteLineRecord +0xC");
_Static_assert(__builtin_offsetof(SpriteLineRecord, x_10) == 0x10, "SpriteLineRecord +0x10");
_Static_assert(__builtin_offsetof(SpriteLineRecord, y_20) == 0x20, "SpriteLineRecord +0x20");

#endif
