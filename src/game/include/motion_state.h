/*
 * The Ninja motion sampler's state, motion_sampler_state (0x40 bytes of .bss), at its retail
 * layout. Its units disagree about the record: motion_sampler_select and the key interpolators
 * (motion_keys_spline_s32 .. motion_keys_linear_f32) see u32 words with the frame at +0x0C, while
 * motion_sampler_scale_channel, motion_sampler_rotation_channel and motion_sampler_position_channel declare the two table cursors as pointers
 * (moving the frame on the host) and motion_sampler_next_node reads a pointer at +0x18. The record
 * keeps retail layout (config/data_layouts.json), and the cursors and the +0x18 word
 * are guest addresses (decision 0008): the node data and its key arrays live in a
 * motion chunk the POF0 relocation (model_chunk_apply_pof0) resolved to guest addresses.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 */

#ifndef SKIES_MOTION_STATE_H
#define SKIES_MOTION_STATE_H

#include "guest.h"

typedef struct SkiesMotionState {
    unsigned int base_00;     /* the current node's {keys[n]; counts[n]} record */
    GuestPtr table_a_04;      /* its key array addresses */
    GuestPtr table_b_08;      /* its key counts */
    float frame_0C;
    unsigned int frame_count_10;
    unsigned int field_14;
    GuestPtr callback_18;
    unsigned char pad_1C[0x40 - 0x1C];
} SkiesMotionState;

_Static_assert(sizeof(SkiesMotionState) == 0x40, "the motion state keeps its retail 0x40 bytes");

extern SkiesMotionState motion_sampler_state;

/* Points the cursors at the current node's record for `channels` channels (1..4). */
static inline void skies_motion_cursors(unsigned int channels) {
    if (channels >= 1 && channels <= 4) {
        motion_sampler_state.table_a_04 = motion_sampler_state.base_00;
        motion_sampler_state.table_b_08 = motion_sampler_state.base_00 + channels * 4;
    }
}

#endif
