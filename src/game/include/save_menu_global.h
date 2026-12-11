/*
 * SaveMenuGlobal: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SAVE_MENU_GLOBAL_H
#define SKIES_SAVE_MENU_GLOBAL_H

typedef struct SaveMenuGlobal {
    unsigned char pad_00[0x14];
    unsigned int field_14;
    unsigned char pad_18[0x4C];
    unsigned int field_64;
} SaveMenuGlobal;

_Static_assert(__builtin_offsetof(SaveMenuGlobal, field_14) == 0x14, "SaveMenuGlobal +0x14");
_Static_assert(__builtin_offsetof(SaveMenuGlobal, field_64) == 0x64, "SaveMenuGlobal +0x64");

#endif
