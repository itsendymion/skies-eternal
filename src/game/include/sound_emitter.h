/*
 * The positional sound-effect tasks' payload (task slot 0), shared by the four creators
 * positional_emitter_start, positional_sfx_start, bound_sfx_start, panned_sfx_start and plain_sfx_start, their callbacks
 * positional_emitter_task, positional_sfx_task_run, bound_sfx_task_run, panned_sfx_task_run and plain_sfx_task_run, the volume
 * helpers positional_sound_volume_pan, positional_sfx_distance_level and sfx_listener_volume_pan, the slot manager bound_sfx_slots_service /
 * sfx_task_give_slot and the list walkers sfx_task_stop_sequence and sfx_tasks_stop_all. Every task is linked
 * into sound_emitter_list through its payload's +0x30/+0x34.
 * Port rule: preserve retail ABI and data assumptions; Decision 0009 (task
 * header) and Decision 0010 (private payloads: a host layout sized by sizeof).
 *
 * Retail allocates 0x4C bytes and every user reads it at retail offsets. The words up
 * to +0x2C are scalars, and the units that declare them with padding read them in
 * place (positional_sfx_distance_level's `u8 pad[0x18]; u32 packed; f32 x, y, z, radius`, bound_sfx_slots_service's
 * `u32 handle; u8 pad[8]; u8 kind, variant; u8; u8 volume`), so +0x00 is the u32
 * sound handle (sound_effect_play's id + 0x100 or a stream id, which sound_handle_is_playing and
 * sound_request_stop_by_id take as a u32), not the `void *` bound_sfx_task_run declared. The owner task
 * and the two list links that follow are host pointers, and most of the family already
 * declares them so (host +0x30/+0x38/+0x40); positional_emitter_start's fade tail follows them.
 * The payload has no other users, so it keeps this host layout and is allocated at
 * sizeof (0x60 bytes; retail's 0x4C covers the same fields).
 */

#ifndef SKIES_OVERRIDE_SOUND_EMITTER_H
#define SKIES_OVERRIDE_SOUND_EMITTER_H

#include "task.h"

typedef struct SkiesSoundEmitter {
    unsigned int handle_00;        /* retail +0x00: sound handle, 0 or 1 when none */
    unsigned int sequence_04;      /* retail +0x04: serial from sfx_sequence_serial (sfx_task_stop_sequence) */
    int value_08;                  /* retail +0x08 */
    unsigned char kind_0c;         /* retail +0x0C: sound_effect_play's effect index */
    unsigned char variant_0d;      /* retail +0x0D: sound_effect_play's variant */
    signed char pan_0e;            /* retail +0x0E: pan slot in sound_emitter_pans, or -1 */
    signed char volume_0f;         /* retail +0x0F: last volume, -0x7F silent */
    unsigned short mode_10;        /* retail +0x10: nonzero: ends once silent (bound_sfx_task_run) */
    unsigned short delay_12;       /* retail +0x12 */
    unsigned int field_14;         /* retail +0x14 */
    unsigned int packed_18;        /* retail +0x18: base volume, table index, object id */
    float x_1c;                    /* retail +0x1C: position, in the source's space */
    float y_20;                    /* retail +0x20 */
    float z_24;                    /* retail +0x24 */
    float radius_28;               /* retail +0x28 */
    SkiesTask *owner_2c;           /* retail +0x2C: the task whose slot 0 is the source */
    SkiesTask *previous_30;        /* retail +0x30: sound_emitter_list list links */
    SkiesTask *next_34;            /* retail +0x34 */
    unsigned int count_38;         /* retail +0x38: positional_emitter_start's fade tail */
    float target_3c;               /* retail +0x3C */
    float current_40;              /* retail +0x40 */
    float rate_44;                 /* retail +0x44 */
    float fade_48;                 /* retail +0x48 */
} SkiesSoundEmitter;

/* The payload of a sound-effect task. */
#define SOUND_EMITTER(task) ((SkiesSoundEmitter *)(task)->slots[0])

_Static_assert(__builtin_offsetof(SkiesSoundEmitter, packed_18) == 0x18, "scalars keep their retail offsets");
_Static_assert(__builtin_offsetof(SkiesSoundEmitter, radius_28) == 0x28, "scalars keep their retail offsets to +0x2C");
_Static_assert(__builtin_offsetof(SkiesSoundEmitter, owner_2c) == 0x30, "the owner task is at host +0x30");
_Static_assert(__builtin_offsetof(SkiesSoundEmitter, next_34) == 0x40, "the list link is at host +0x40");
_Static_assert(__builtin_offsetof(SkiesSoundEmitter, fade_48) == 0x58, "the fade tail follows the links");
_Static_assert(sizeof(SkiesSoundEmitter) == 0x60, "the payload is 0x60 host bytes");

#endif
