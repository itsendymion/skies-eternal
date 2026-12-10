/*
 * The ground collision pool's resource node, 0x90 bytes, at its retail layout.
 *
 * ground_pool_register registers a model file's ground bodies ("GOBJ"/"GRND" chunks,
 * src/formats/model_data.c) as one pool: a single arena_allocate_tracked block holding the
 * 8-byte entries, a 0x1C-byte special per other chunk and then one node per record
 * with chunks, and a 0x10-byte slot in the pool table collision_pool_table (collision_pool_slots,
 * eight slots, collision_pool_table_reset). The pool units walk the nodes by their retail 0x90
 * stride and read them at retail offsets (collision_resource_find, collision_resource_select_entry, ground_floor_pool_position,
 * ground_probe_pool_state, ground_resource_set_links ...), and collision_resource_find hands a node to the field actors,
 * which keep it in their +0x1B4 slot (and +0x25C, the secondary resource) and bind
 * its transform to their own vectors. So the node keeps retail's layout, and the
 * words that hold addresses are guest addresses (decision 0008):
 *   +0x08 the selected entry, an 8-byte {GuestPtr body; s16 kind; s16 index} in the
 *         pool block (ground_pool_register, collision_resource_select_entry; read by pool_resource_set_matrices, ground_test_position,
 *         resource_carry_point ...);
 *   +0x0C the motion path sampled at +0x10 (path_object_apply_frame via motion_drive_targets_from_path): an entry
 *         of a field record's +0x1C chunk list, file data (door_actor_motion_start, door_motion_start;
 *         door_actor_task reads its length at +0x04);
 *   +0x1C, +0x20, +0x24, +0x28, +0x2C the five transform components (position f32[3],
 *         scale f32[3], rotation s32[3], second position f32[3], second rotation
 *         s32[3]). ground_pool_register points them at the node's own cache (+0x30 .. +0x60);
 *         the actors rebind them to their own position (+0x38), rotation (+0x44),
 *         offset position (+0xB4) and offset rotation (+0xC0), and point them back at
 *         the cache when they let go (platform_actor_task). resource_cache_transforms copies them into the
 *         cache; resource_carry_point_two, pool_resource_set_matrices, ground_probe_node_tree apply them.
 * Everything these slots point at is MEM1 (the pool block, a loaded model file, a
 * task's actor payload), so GUEST() converts it. +0x14 (s32) and +0x18 (f32) are 0 at
 * creation and have no reader. The 0x34-byte collision state ground_probe_state_new allocates
 * (actor +0x1B8) is a different object, all scalars: position, normal and offset
 * f32[3] at +0x00/+0x0C/+0x18, flags +0x24, pool and resource selectors +0x28/+0x2A,
 * their indices +0x2C/+0x2E, query flags +0x30.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 */

#ifndef SKIES_GROUND_POOL_H
#define SKIES_GROUND_POOL_H

#include "guest.h"

/* An entry of the pool block: a chunk body, kind 2 (node tree) or 1 (grid). */
typedef struct SkiesGroundEntry {
    GuestPtr body_00;
    short kind_04;
    short index_06;
} SkiesGroundEntry;

typedef struct SkiesGroundNode {
    int base_00;                    /* first entry index */
    short index_04;                 /* selected entry index, -1 for none */
    unsigned short flags_06;        /* update flags: 1 first transform, 2 second, 4 node tree */
    GuestPtr entry_08;              /* SkiesGroundEntry, the selected entry */
    GuestPtr path_0C;               /* motion path (file data) */
    float frame_10;                 /* frame on the path */
    int field_14;
    float field_18;
    GuestPtr position_1C;           /* f32[3] */
    GuestPtr scale_20;              /* f32[3] */
    GuestPtr rotation_24;           /* s32[3] */
    GuestPtr position2_28;          /* f32[3] */
    GuestPtr rotation2_2C;          /* s32[3] */
    float position_30[3];           /* the transform cache, and its default storage */
    float scale_3C[3];
    int rotation_48[3];
    float position2_54[3];
    int rotation2_60[3];
    short links_6C[0x10];           /* linked node indices (ground_resource_set_links) */
    short link_count_8C;
    unsigned short selector_8E;     /* the record key collision_resource_find looks for */
} SkiesGroundNode;

_Static_assert(sizeof(SkiesGroundEntry) == 0x8, "pool entries keep their retail 8 bytes");
_Static_assert(sizeof(SkiesGroundNode) == 0x90, "pool nodes keep their retail 0x90 bytes");
_Static_assert(__builtin_offsetof(SkiesGroundNode, flags_06) == 0x06, "the update flags are retail +0x06");
_Static_assert(__builtin_offsetof(SkiesGroundNode, entry_08) == 0x08, "the entry is retail +0x08");
_Static_assert(__builtin_offsetof(SkiesGroundNode, path_0C) == 0x0C, "the path is retail +0x0C");
_Static_assert(__builtin_offsetof(SkiesGroundNode, position_1C) == 0x1C, "the transform pointers start at retail +0x1C");
_Static_assert(__builtin_offsetof(SkiesGroundNode, rotation2_2C) == 0x2C, "the transform pointers end at retail +0x2C");
_Static_assert(__builtin_offsetof(SkiesGroundNode, position_30) == 0x30, "the transform cache starts at retail +0x30");
_Static_assert(__builtin_offsetof(SkiesGroundNode, rotation_48) == 0x48, "the cached rotation is retail +0x48");
_Static_assert(__builtin_offsetof(SkiesGroundNode, position2_54) == 0x54, "the cached second position is retail +0x54");
_Static_assert(__builtin_offsetof(SkiesGroundNode, rotation2_60) == 0x60, "the cached second rotation is retail +0x60");
_Static_assert(__builtin_offsetof(SkiesGroundNode, links_6C) == 0x6C, "the links are retail +0x6C");
_Static_assert(__builtin_offsetof(SkiesGroundNode, selector_8E) == 0x8E, "the key is retail +0x8E");

#endif
