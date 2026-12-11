/*
 * MapLabelSpriteGroup: the record at map_label_sprite_group.
 * The map label panel's sprite group
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto map_label_sprite_group itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_MAP_LABEL_SPRITE_GROUP_H
#define SKIES_MAP_LABEL_SPRITE_GROUP_H

typedef struct MapLabelSpriteGroup {
    unsigned char pad_00[0x14];
    float x_14;
    float y_18;
} MapLabelSpriteGroup;

_Static_assert(__builtin_offsetof(MapLabelSpriteGroup, x_14) == 0x14, "map_label_sprite_group +0x14");
_Static_assert(__builtin_offsetof(MapLabelSpriteGroup, y_18) == 0x18, "map_label_sprite_group +0x18");

#endif
