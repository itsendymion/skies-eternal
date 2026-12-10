/*
 * The two route owners route_owners[2] (docs/decisions/0010-battle-objects-and-data.md,
 * "Private payloads"): a HOST layout, with real pointers. ship_route_owners_init allocates each
 * owner (retail 0x62C bytes from arena_allocate_counted_flagged_list0) and ship_route_segment_release frees it; nothing else
 * sizes or indexes the block, and the only code that reaches it is the ship_spec_value_match_flag and
 * ship_record_build_transform..ship_motion_channel_retarget family, which agrees on this shape. The decomp's own views
 * put retail-offset padding before 8-byte pointers, so on the host each compiled to a
 * different layout (ship_party_average_position wrote the mean position at +0x614 where ship_aim_relative_angles and
 * ship_motion_channel_retarget read +0x5F4; ship_route_owner_effect_slot cleared 0x38 bytes at +0x604 of a 0x62C block).
 * Every user includes this header instead, and ship_route_owners_init allocates sizeof.
 *
 * The retail offset of each field is given beside it. Evidence:
 *   +0x00..+0x10  ship_route_owner_register stores them in order: the task field_index_spawned_object returns for the
 *                 primary's id, the primary (an actor payload: ship_camera_slot_setup, ship_follow_side_transform
 *                 read +0x04), the callback ship_owner_update_frame calls with the primary, the
 *                 value ship_resource_name_prefix_class returns, and the secondary work block (+0x10:
 *                 ship_route_reset_frame_state, ship_route_advance_progress, ship_route_reset_progress, ship_effect_slot_bind, ship_owners_reset_work_blocks,
 *                 ship_lane_building, ship_board_mark_range_lanes; ship_gun_turret_task takes it as its 0xA00 model).
 *   +0x14..+0x9C  ship_owner_bind_matrices binds two matrices and saves 0x40-byte copies of the
 *                 previous ones; ship_follow_side_transform and ship_gun_turret_task read the pointers.
 *   +0x9C..+0x5F4 ship_route_owner_register_motion's 0x18-byte records: mode 0, mode 1 [8], output [8],
 *                 input [32], mode 3 [8]. Views that start at a record's +0x10 context
 *                 (an actor payload whose +0x1EC byte is a dirty flag): ship_record_build_transform and
 *                 ship_camera_slot_setup (mode 0, +0xAC), ship_party_average_position and ship_side_gather_bounds (output 0..3,
 *                 +0x184/+0x19C/+0x1B4/+0x1CC), ship_pick_slot_facing_farthest, ship_records_clear_pending_flags and ship_owner_mark_output_pending
 *                 (output, from +0x184, pending word at +0x188), ship_records_clear_pending_flags (input, from
 *                 +0x244). ship_resource_slots_refresh copies whole records from input (+0x234) to
 *                 output (+0x174).
 *   +0x5F4..+0x604 the mean ship offset and its valid flag: ship_party_average_position writes them,
 *                 ship_side_gather_bounds, ship_aim_relative_angles and ship_motion_channel_retarget read them.
 *   +0x604..+0x62C the effect slot ship_route_owner_effect_slot sets up (index, mode, owner task) and
 *                 ship_effect_slot_start_deferred/ship_effect_slot_enable run; ship_spec_value_match_flag raises its pending word
 *                 (+0x61C). Its host shape is the one ship_effect_slot_start_deferred and ship_effect_slot_enable
 *                 already compile to, so those two units are unchanged.
 */
#ifndef SKIES_OVERRIDE_ROUTE_OWNER_H
#define SKIES_OVERRIDE_ROUTE_OWNER_H

typedef void (*SkiesRouteCallback)(void *primary);

/* A motion record (ship_route_owner_register_motion), retail 0x18 bytes. */
typedef struct SkiesRouteRecord {
    unsigned int mode;            /* retail +0x00 */
    unsigned int slot;            /* retail +0x04 */
    float value_a;                /* retail +0x08 */
    float value_b;                /* retail +0x0C */
    void *context;                /* retail +0x10: actor payload (retail layout) */
    unsigned int pending;         /* retail +0x14 */
} SkiesRouteRecord;

/* The effect slot (ship_route_owner_effect_slot, ship_effect_slot_start_deferred, ship_effect_slot_enable), retail 0x28 bytes. */
typedef struct SkiesRouteEffect {
    signed int index;             /* retail +0x00 */
    signed int mode;              /* retail +0x04 */
    void *owner;                  /* retail +0x08: the owner's resource task */
    signed int kind;              /* retail +0x0C */
    signed int position;          /* retail +0x10 */
    signed int depth;             /* retail +0x14 */
    signed int pending;           /* retail +0x18 */
    signed int ready;             /* retail +0x1C */
    signed int active;            /* retail +0x20 */
    signed int handle;            /* retail +0x24 */
} SkiesRouteEffect;

typedef struct SkiesRouteVec3 {
    float x;
    float y;
    float z;
} SkiesRouteVec3;

typedef struct SkiesRouteOwner {
    void *resource;               /* retail +0x00: task from field_index_spawned_object */
    unsigned char *primary;       /* retail +0x04: actor payload */
    SkiesRouteCallback callback;  /* retail +0x08 */
    unsigned int value;           /* retail +0x0C: ship_resource_name_prefix_class(primary) */
    unsigned char *secondary;     /* retail +0x10: work block */
    void *matrix_a;               /* retail +0x14 */
    void *matrix_b;               /* retail +0x18 */
    char saved_a[0x40];           /* retail +0x1C */
    char saved_b[0x40];           /* retail +0x5C */
    SkiesRouteRecord mode0;       /* retail +0x9C */
    SkiesRouteRecord mode1[8];    /* retail +0xB4 */
    SkiesRouteRecord output[8];   /* retail +0x174 */
    SkiesRouteRecord input[32];   /* retail +0x234 */
    SkiesRouteRecord mode3[8];    /* retail +0x534 */
    SkiesRouteVec3 offset;        /* retail +0x5F4 */
    signed int valid;             /* retail +0x600 */
    SkiesRouteEffect effect;      /* retail +0x604 */
} SkiesRouteOwner;                /* retail 0x62C */

/* Defined by ship_owner_bind_matrices. */
extern SkiesRouteOwner *route_owners[];

_Static_assert(sizeof(SkiesRouteRecord) == 0x20, "a record is 0x20 host bytes");
_Static_assert(__builtin_offsetof(SkiesRouteRecord, context) == 0x10, "record context is host +0x10");
_Static_assert(__builtin_offsetof(SkiesRouteRecord, pending) == 0x18, "record pending word is host +0x18");

_Static_assert(__builtin_offsetof(SkiesRouteEffect, mode) == 0x04, "effect mode is where ship_effect_slot_start_deferred reads it");
_Static_assert(__builtin_offsetof(SkiesRouteEffect, owner) == 0x08, "effect owner is where ship_effect_slot_start_deferred reads it");
_Static_assert(__builtin_offsetof(SkiesRouteEffect, kind) == 0x10, "effect kind is where ship_effect_slot_start_deferred reads it");
_Static_assert(__builtin_offsetof(SkiesRouteEffect, pending) == 0x1C, "effect pending is where ship_effect_slot_start_deferred reads it");
_Static_assert(__builtin_offsetof(SkiesRouteEffect, handle) == 0x28, "effect handle is where ship_effect_slot_start_deferred reads it");
_Static_assert(sizeof(SkiesRouteEffect) == 0x30, "the effect slot is 0x30 host bytes");

_Static_assert(__builtin_offsetof(SkiesRouteOwner, callback) == 0x10, "callback is host +0x10");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, value) == 0x18, "value is host +0x18");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, secondary) == 0x20, "secondary is host +0x20");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, matrix_a) == 0x28, "matrix_a is host +0x28");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, saved_a) == 0x38, "saved_a is host +0x38");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, mode0) == 0xB8, "mode 0 record is host +0xB8");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, output) == 0x1D8, "output records are host +0x1D8");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, input) == 0x2D8, "input records are host +0x2D8");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, mode3) == 0x6D8, "mode 3 records are host +0x6D8");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, offset) == 0x7D8, "offset is host +0x7D8");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, valid) == 0x7E4, "valid is host +0x7E4");
_Static_assert(__builtin_offsetof(SkiesRouteOwner, effect) == 0x7E8, "effect slot is host +0x7E8");
_Static_assert(sizeof(SkiesRouteOwner) == 0x818, "an owner is 0x818 host bytes");

#endif
