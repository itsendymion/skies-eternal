/*
 * FieldMenuSprites2: what field_menu_sprites2 points at.
 * The 0x14-byte sprite file indexing entry 2 of /field/HrsBin_Status.mll (party panels, member icons); null while the field menu is closed
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto field_menu_sprites2 itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FIELD_MENU_SPRITES2_H
#define SKIES_FIELD_MENU_SPRITES2_H

typedef struct FieldMenuSprites2 {
    void *base;
    unsigned int count;
    unsigned char pad_0C[0x4];
    void *offsets;
} FieldMenuSprites2;

_Static_assert(__builtin_offsetof(FieldMenuSprites2, base) == 0x0, "field_menu_sprites2 +0x0");
_Static_assert(__builtin_offsetof(FieldMenuSprites2, count) == 0x8, "field_menu_sprites2 +0x8");
_Static_assert(__builtin_offsetof(FieldMenuSprites2, offsets) == 0x10, "field_menu_sprites2 +0x10");

#endif
