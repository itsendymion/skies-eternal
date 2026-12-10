/*
 * The ship-battle display control (a gun or cannon effect slot) and the emitter state
 * it owns, kept at retail layout with guest addresses in their pointer words (guest.h).
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * The display control is a 0x70-byte block: ship_selector_create_work_slot allocates one for a selector
 * object's step sound, ship_two_cannon_attack_task (and ship_gun_turret_task) embed two in their work objects.
 * ship_gun_display_init and ship_cannon_display_init clear 0x70 bytes and fill +0x34/+0x3C/+0x50/+0x58 with
 * id ranges (ship_id_range_reserve_30 returns an int) and +0x6C with the emitter state;
 * ship_effect_slot_bind binds it; ship_gun_display_post_sound, ship_cannon_display_fire, ship_cannon_display_pose, ship_cannon_display_reset,
 * ship_display_control_release_emitter and ship_cannon_display_set_enabled (`int[0x12]`, +0x48) read and write it. Each decomp view
 * put 8-byte pointers behind retail padding, so the units disagreed on the host
 * (ship_cannon_display_fire's state at host +0x78, ship_effect_slot_bind's at +0x88, ship_cannon_display_reset reading the
 * raw +0x6C) and the later fields ran past the 0x70 block. Every word keeps its retail
 * offset here: the bound task (+0x28), the effect tasks effect_manager_copy returns (+0x44,
 * +0x5C, +0x60, +0x64), the counter block (+0x68: the aux block a ship actor holds at
 * +0x1E4, already a guest address there) and the emitter state (+0x6C) are guest
 * addresses.
 *
 * The emitter state is the 0x54-byte block ship_emitter_allocate allocates: ship_display_control_configure_emitter fills
 * +0x08/+0x0C/+0x10/+0x3C/+0x40/+0x44, ship_emitter_arm arms +0x00 and the pose at
 * +0x14..+0x2C, ship_state_header_clear clears +0x00..+0x08 and ship_display_control_run_emitter reads it. Its record
 * block (+0x0C, the same aux block: records of 0x1C bytes from +0x14), its output
 * (+0x10, the ship-battle record's +0x18 word block) and its owner task (+0x44) are
 * guest addresses.
 */
#ifndef SKIES_OVERRIDE_DISPLAY_CONTROL_H
#define SKIES_OVERRIDE_DISPLAY_CONTROL_H

#include "guest.h"

typedef struct SkiesDisplayVec {
    float x;
    float y;
    float z;
} SkiesDisplayVec;

typedef struct SkiesDisplayControl {
    signed int value_00;          /* retail +0x00: side (ship_effect_slot_bind value_2) */
    signed int value_04;          /* retail +0x04: owner id */
    signed int mode_08;           /* retail +0x08: mode, the counter row index */
    SkiesDisplayVec source_0c;    /* retail +0x0C: local source position */
    SkiesDisplayVec input_18;     /* retail +0x18: transformed position */
    unsigned int resource_24;     /* retail +0x24: bound task's id */
    GuestPtr object_28;           /* retail +0x28: bound task (slot 0: an actor) */
    signed int active_2c;         /* retail +0x2C */
    signed int resource_a_30;     /* retail +0x30 */
    signed int handle_a_34;       /* retail +0x34: id range (ship_id_range_reserve_30) */
    signed int resource_b_38;     /* retail +0x38 */
    signed int handle_b_3c;       /* retail +0x3C: id range */
    signed int timer_40;          /* retail +0x40 */
    GuestPtr entry_b_44;          /* retail +0x44: effect task (effect_manager_copy) */
    signed int resource_c_48;     /* retail +0x48 */
    signed int resource_d_4c;     /* retail +0x4C */
    signed int handle_c_50;       /* retail +0x50: id range */
    signed int resource_e_54;     /* retail +0x54 */
    signed int handle_d_58;       /* retail +0x58: id range */
    GuestPtr entry_a_5c;          /* retail +0x5C: effect task */
    GuestPtr entry_c_60;          /* retail +0x60: effect task */
    GuestPtr entry_d_64;          /* retail +0x64: effect task */
    GuestPtr counters_68;         /* retail +0x68: aux block, counter rows */
    GuestPtr state_6c;            /* retail +0x6C: emitter state (ship_emitter_allocate) */
} SkiesDisplayControl;

_Static_assert(__builtin_offsetof(SkiesDisplayControl, object_28) == 0x28, "bound task is retail +0x28");
_Static_assert(__builtin_offsetof(SkiesDisplayControl, entry_b_44) == 0x44, "effect task is retail +0x44");
_Static_assert(__builtin_offsetof(SkiesDisplayControl, resource_c_48) == 0x48, "ship_cannon_display_set_enabled writes retail +0x48");
_Static_assert(__builtin_offsetof(SkiesDisplayControl, entry_a_5c) == 0x5C, "effect task is retail +0x5C");
_Static_assert(__builtin_offsetof(SkiesDisplayControl, counters_68) == 0x68, "counter block is retail +0x68");
_Static_assert(__builtin_offsetof(SkiesDisplayControl, state_6c) == 0x6C, "emitter state is retail +0x6C");
_Static_assert(sizeof(SkiesDisplayControl) == 0x70, "the display control is 0x70 bytes");

typedef struct SkiesEmitterState {
    signed int active_00;         /* retail +0x00 */
    signed short fired_04;        /* retail +0x04 */
    signed short latched_06;      /* retail +0x06 */
    signed int index_08;          /* retail +0x08: record index (the mode) */
    GuestPtr records_0c;          /* retail +0x0C: aux block, 0x1C records from +0x14 */
    GuestPtr output_10;           /* retail +0x10: ship-battle record +0x18 */
    SkiesDisplayVec position_14;  /* retail +0x14 */
    signed int rotation_20[3];    /* retail +0x20 */
    unsigned char pad_2c[0x10];
    signed int value_3c;          /* retail +0x3C */
    signed int value_40;          /* retail +0x40 */
    GuestPtr owner_44;            /* retail +0x44: bound task */
    unsigned char pad_48[0x0C];
} SkiesEmitterState;

_Static_assert(__builtin_offsetof(SkiesEmitterState, records_0c) == 0x0C, "record block is retail +0x0C");
_Static_assert(__builtin_offsetof(SkiesEmitterState, output_10) == 0x10, "output is retail +0x10");
_Static_assert(__builtin_offsetof(SkiesEmitterState, position_14) == 0x14, "pose is retail +0x14 (ship_emitter_arm)");
_Static_assert(__builtin_offsetof(SkiesEmitterState, value_3c) == 0x3C, "values are retail +0x3C/+0x40");
_Static_assert(__builtin_offsetof(SkiesEmitterState, owner_44) == 0x44, "owner task is retail +0x44");
_Static_assert(sizeof(SkiesEmitterState) == 0x54, "the emitter state is 0x54 bytes (ship_emitter_allocate)");

#endif
