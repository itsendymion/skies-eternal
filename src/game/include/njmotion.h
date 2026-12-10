/*
 * The Ninja motion engine's dispatch records, motion_dispatch_records (two 0x48-byte records
 * in .bss), at their retail layout; motion_dispatch points at the current one
 * (motion_select_dispatch_record selects it by the 0x48 stride). The units disagree about the record:
 * motion_start_record and motion_step_record see u32 words, motion_sample_vector_halfword_record and the six dispatchers
 * motion_read_s16_nearest .. motion_read_f32_vector declare the node descriptor and the two table cursors
 * as pointers and the interpolators at +0x24..+0x30 as function pointers, and
 * motion_resolve_node and motion_setup_active_record declare the five readers at +0x34..+0x44 as function
 * pointers, which on the host would move every later field. The record keeps retail
 * layout (it lives in the retail image), and its pointer slots hold guest addresses
 * (decision 0008): the node descriptor and the cursors point into a motion chunk the
 * POF0 relocation (model_chunk_apply_pof0) resolved to guest addresses, and the function slots
 * hold the functions' retail addresses, which motion_start_record copies as they are from
 * the tables motion_vector_interpolators, motion_s32_angle_interpolators, motion_one_angle_interpolators and motion_s16_angle_readers and
 * motion_setup_active_record stores with GUEST(). Call a function slot as ((type)HOST(slot))(...).
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 */

#ifndef SKIES_NJMOTION_H
#define SKIES_NJMOTION_H

#include "guest.h"

typedef struct SkiesNjDispatch {
    GuestPtr node_00;         /* the current node's {keys[n]; counts[n]} record */
    unsigned int keys_size_04; /* n * 4 */
    unsigned int node_size_08; /* n * 8, the record's size */
    GuestPtr keys_0C;         /* cursor into the record's key array addresses */
    GuestPtr counts_10;       /* cursor into the record's key counts */
    float frame_14;
    unsigned int frame_count_18;
    unsigned int index_1C;    /* the channel the next reader consumes */
    unsigned int flags_20;    /* the motion's type halfword */
    GuestPtr interpolate_24;  /* f32 vectors: motion_f32_vector_at (linear) or motion_f32_vector_spline_at (spline) */
    GuestPtr interpolate_28;  /* s32 angles: motion_s32_angles_at */
    GuestPtr interpolate_2C;  /* one s32 angle: motion_s32_angle_at */
    GuestPtr interpolate_30;  /* s16 angles: motion_s16_angles_at */
    GuestPtr read_pos_34;
    GuestPtr read_angles_38;
    GuestPtr read_scale_3C;
    GuestPtr read_rot_40;     /* quaternion */
    GuestPtr read_short_angles_44;
} SkiesNjDispatch;

_Static_assert(sizeof(SkiesNjDispatch) == 0x48, "a motion dispatch record keeps its retail 0x48 bytes");

/* An interpolator: the channel's keys, their count, the output and the frame. */
typedef void (*SkiesNjInterpolator)(void *keys, unsigned int count, void *out, float frame);

/* A reader: fills its output from the next channel; 0 when the channel has no keys. */
typedef int (*SkiesNjReader)(void *out);

extern SkiesNjDispatch *motion_dispatch;

/* The model drawer a tree walk calls for each node's model. */
typedef struct RenderDispatch {
    unsigned int field_0;
    unsigned int field_4;
    unsigned int field_8;
    void (*callback)(void *model);
} RenderDispatch;

extern RenderDispatch *node_render_dispatch;

/*
 * The shape motion records, shape_dispatch_records (two 0x24-byte records in .bss); shape_dispatch
 * points at the current one (shape_select_record selects it by the 0x24 stride). The prefix
 * matches SkiesNjDispatch: shape_setup_record, shape_step_past_node and shape_morph_and_step see u32 words,
 * while shape_morph_model and shape_morph_model_blended declare the two cursors as pointers. The cursors
 * point into a shape motion chunk ("NSSM"), whose node records are {keys[n];
 * counts[n]} with the vertex channel (type flag 0x10) before the normal channel
 * (0x20), and whose keys are 8 bytes, {u32 frame; u32 value array address}, the
 * array holding three f32 per vertex (shape_morph_between_keys).
 */
typedef struct SkiesNjShapeDispatch {
    GuestPtr node_00;
    unsigned int keys_size_04;
    unsigned int node_size_08;
    GuestPtr keys_0C;
    GuestPtr counts_10;
    float frame_14;
    unsigned int frame_count_18;
    unsigned int index_1C;
    unsigned int flags_20;
} SkiesNjShapeDispatch;

_Static_assert(sizeof(SkiesNjShapeDispatch) == 0x24, "a shape motion record keeps its retail 0x24 bytes");

extern SkiesNjShapeDispatch *shape_dispatch;

/* A shape key: the frame and the address of its f32 value array. */
typedef struct SkiesNjShapeKey {
    unsigned int frame_00;
    GuestPtr values_04;
} SkiesNjShapeKey;

/*
 * The vertex stream states, vertex_stream_states (two 0x1C-byte records in .bss); vertex_stream_active
 * points at the current one (vertex_stream_select_state selects it by the 0x1C stride). vertex_stream_start
 * and vertex_stream_step keep +0x00 and +0x10 as u32 words and read through them;
 * vertex_stream_blend_chunks and vertex_stream_blend_attribute_chunk declare +0x10 as a pointer, which on the host would
 * move +0x14 and +0x18. Both words are guest addresses: +0x00 walks the input
 * record's 8-byte pairs, and +0x10 is the current pair's first word.
 */
typedef struct SkiesNjStreamState {
    GuestPtr pairs_00;
    float frame_04;
    unsigned int word_08;
    int count_0C;           /* the current pair's second word */
    GuestPtr records_10;    /* the current pair's first word: 8-byte records */
    unsigned int uses_14;
    unsigned int index_18;
} SkiesNjStreamState;

_Static_assert(sizeof(SkiesNjStreamState) == 0x1C, "a vertex stream state keeps its retail 0x1C bytes");

extern SkiesNjStreamState *vertex_stream_active;

/*
 * A motion link: two motions and their frames, at retail layout with the motions as
 * guest addresses (route_object_draw_blended fills it from the actor's retail-layout slots and
 * model_draw_blended_motions passes it on). motion_setup_linked_records reads it as {first; second; first frame;
 * second frame}, shape_setup_linked_records the same shape for two shape motions.
 */
typedef struct SkiesNjMotionLink {
    GuestPtr first_00;
    GuestPtr second_04;
    float first_frame_08;
    float second_frame_0C;
} SkiesNjMotionLink;

_Static_assert(sizeof(SkiesNjMotionLink) == 0x10, "a motion link keeps its retail 0x10 bytes");

#endif
