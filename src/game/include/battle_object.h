/*
 * The battle object and the battle state (docs/decisions/0010-battle-objects-and-data.md).
 *
 * A battle object is the slot-0 payload of a battle task. Its creators (battle_character_create_object,
 * battle_effect_character_create, and the stage, command and effect creators that build the same shape)
 * allocate 0x58 retail bytes: a 0x4C-byte model reference, a pointer at +0x4C and an
 * 8-byte tail. About 336 decomp views declare `u8 pad[0x4C]; State *state;`, which the
 * host compiles to a pointer at +0x50, so the object keeps that host shape:
 *   +0x00..+0x4B  the retail model reference (battle_model_reference_fill), pointers as guest addresses
 *   +0x4C         unused (alignment)
 *   +0x50         HOST pointer: the battle state (or the kind's own record)
 *   +0x58         the retail tail, retail +0x50..+0x57
 * and is allocated at sizeof(BattleObject). Overrides that read raw retail +0x4C read
 * +0x50, and raw retail +0x50/+0x54 read +0x58/+0x5C. The other battle task payloads of
 * the same retail shape (words up to +0x4B, a pointer at +0x4C, a tail) keep this host
 * shape too: the stage objects (battle_stage_object_create, battle_stage_state) and the group-3 command
 * payloads (fn_80038xxx..fn_8003Dxxx and their callbacks). Their own words below +0x4C
 * are 4-byte slots, so a pointer there is a guest address.
 *
 * The battle state is 0x29C bytes (arena_allocate_filled(.., 0x29C)) in retail layout; every
 * pointer member is a guest address (decision 0008). Fields named here are the ones
 * the decomp's views agree on; the slots are listed with what they hold. The other
 * +0x4C pointees (command child records, the stage objects' 0x54-byte extra record)
 * also keep retail layout with guest addresses, so their creators' retail sizes hold.
 *
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 */

#ifndef SKIES_OVERRIDE_BATTLE_OBJECT_H
#define SKIES_OVERRIDE_BATTLE_OBJECT_H

#include "guest.h"

/*
 * battle_model_reference_fill's output, 0x4C bytes. Its creators memset it, set the scale to 1 and
 * fill the slots from the registry node (battle_resource_node_find_or_load_empty) and its model entry
 * (battle_model_record_first_chunk_item). Kinds that are not models (stage objects, command payloads) keep
 * their own words in the same 4-byte slots; any pointer among them is a guest address.
 */
typedef struct BattleModelRef {
    GuestPtr model_00;          /* the entry's model (NJS object) */
    unsigned int word_04;
    GuestPtr resource_08;       /* the entry's texture resource, or the container's */
    unsigned int word_0C;       /* stage objects: auxiliary record (a guest address) */
    GuestPtr handle_10;         /* the registry node (BattleResourceNode, battle_resource_node_find_or_load_empty) */
    short count_14;             /* node count (battle_tree_count_nodes) */
    short id_16;
    unsigned char bytes_18[0x1C]; /* per-kind: position +0x1C, rotation +0x28 */
    float scale_34[3];
    unsigned int loaded_40;     /* texture_cache_register_list's s32 status for resource_08's textures */
    unsigned int word_44;
    GuestPtr secondary_48;      /* mode 3: the container's resource */
} BattleModelRef;

typedef struct BattleState BattleState;

typedef struct BattleObject {
    BattleModelRef ref_00;      /* retail +0x00 */
    unsigned int unused_4C;
    BattleState *state_50;      /* retail +0x4C, a host pointer */
    unsigned char tail_58[8];   /* retail +0x50 */
} BattleObject;

/* The battle state, retail layout. */
struct BattleState {
    signed char slot_00;        /* index in battle_character_tasks (or the parent's kind) */
    unsigned char byte_01;
    short id_02;
    signed char secondary_04;   /* secondary id (battle_object_copy_registry_position) */
    unsigned char byte_05;
    short selector_06;          /* selector pair (battle_match_dispatch_entries_temporary) */
    short selector_08;
    unsigned char bytes_0A[0x52];
    GuestPtr ptr_5C;            /* animation / clip record */
    GuestPtr ptr_60;            /* blend / secondary record */
    unsigned char bytes_64[0x78];
    GuestPtr records_DC;        /* the .std records (0x18 stride) */
    GuestPtr callback_E0;       /* a retail function address */
    unsigned char bytes_E4[8];
    unsigned int flags_EC;
    unsigned int flags_F0;
    unsigned char bytes_F4[0x34];
    float value_128;
    float value_12C;
    unsigned char bytes_130[0x24];
    GuestPtr model_154;         /* model / node table */
    GuestPtr resource_158;
    unsigned char bytes_15C[0x80];
    GuestPtr owner_1DC;         /* the parent / owner task (battle_state +0x08) */
    GuestPtr tasks_1E0[3];      /* child tasks (battle_attachment_model_task) */
    unsigned char bytes_1EC[8];
    GuestPtr model_1F4;
    unsigned char bytes_1F8[4];
    GuestPtr matrix_1FC;
    unsigned char bytes_200[0x18];
    GuestPtr destination_218;
    unsigned char bytes_21C[0xC];
    GuestPtr resource_228;
    unsigned char bytes_22C[0x54];
    int angles_280[3];          /* s32 rotation angles (battle_character_draw_second_pass) */
    unsigned char bytes_28C[4];
    GuestPtr records_290;       /* battle_command_set_pose_task */
    unsigned char bytes_294[4];
    GuestPtr list_298;
};

#define BATTLE_STATE_SIZE 0x29C

_Static_assert(sizeof(BattleModelRef) == 0x4C, "the model reference is 0x4C retail bytes");
_Static_assert(__builtin_offsetof(BattleModelRef, handle_10) == 0x10, "handle at +0x10");
_Static_assert(__builtin_offsetof(BattleModelRef, scale_34) == 0x34, "scale at +0x34");
_Static_assert(__builtin_offsetof(BattleModelRef, loaded_40) == 0x40, "texture status at +0x40");
_Static_assert(__builtin_offsetof(BattleModelRef, secondary_48) == 0x48, "secondary at +0x48");
_Static_assert(sizeof(BattleObject) == 0x60, "the host battle object is 0x60 bytes");
_Static_assert(__builtin_offsetof(BattleObject, state_50) == 0x50, "`u8 pad[0x4C]; State *` lands at +0x50");
_Static_assert(__builtin_offsetof(BattleObject, tail_58) == 0x58, "the retail tail follows the state");
_Static_assert(sizeof(BattleState) == BATTLE_STATE_SIZE, "the battle state is 0x29C retail bytes");
_Static_assert(__builtin_offsetof(BattleState, ptr_5C) == 0x5C, "state +0x5C");
_Static_assert(__builtin_offsetof(BattleState, records_DC) == 0xDC, "state +0xDC");
_Static_assert(__builtin_offsetof(BattleState, flags_EC) == 0xEC, "state +0xEC");
_Static_assert(__builtin_offsetof(BattleState, flags_F0) == 0xF0, "state +0xF0");
_Static_assert(__builtin_offsetof(BattleState, value_128) == 0x128, "state +0x128");
_Static_assert(__builtin_offsetof(BattleState, model_154) == 0x154, "state +0x154");
_Static_assert(__builtin_offsetof(BattleState, owner_1DC) == 0x1DC, "state +0x1DC");
_Static_assert(__builtin_offsetof(BattleState, model_1F4) == 0x1F4, "state +0x1F4");
_Static_assert(__builtin_offsetof(BattleState, matrix_1FC) == 0x1FC, "state +0x1FC");
_Static_assert(__builtin_offsetof(BattleState, destination_218) == 0x218, "state +0x218");
_Static_assert(__builtin_offsetof(BattleState, resource_228) == 0x228, "state +0x228");
_Static_assert(__builtin_offsetof(BattleState, angles_280) == 0x280, "state +0x280");
_Static_assert(__builtin_offsetof(BattleState, records_290) == 0x290, "state +0x290");
_Static_assert(__builtin_offsetof(BattleState, list_298) == 0x298, "state +0x298");

/* The state of a battle object (host pointer at +0x50). */
#define BATTLE_OBJECT_STATE(object) (((BattleObject *)(object))->state_50)

#endif
