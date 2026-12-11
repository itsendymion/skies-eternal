/*
 * FieldQueuedSpriteGroups: what field_queued_sprite_groups points at.
 * The field's queue of sprite groups to draw this frame (0x1B8 bytes)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto field_queued_sprite_groups itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FIELD_QUEUED_SPRITE_GROUPS_H
#define SKIES_FIELD_QUEUED_SPRITE_GROUPS_H

typedef struct FieldQueuedSpriteGroups {
    unsigned char pad_00[0x1C];
    float scale;
    float rate;
    float offset;
    int kind;
} FieldQueuedSpriteGroups;

_Static_assert(__builtin_offsetof(FieldQueuedSpriteGroups, scale) == 0x1C, "field_queued_sprite_groups +0x1C");
_Static_assert(__builtin_offsetof(FieldQueuedSpriteGroups, rate) == 0x20, "field_queued_sprite_groups +0x20");
_Static_assert(__builtin_offsetof(FieldQueuedSpriteGroups, offset) == 0x24, "field_queued_sprite_groups +0x24");
_Static_assert(__builtin_offsetof(FieldQueuedSpriteGroups, kind) == 0x28, "field_queued_sprite_groups +0x28");

#endif
