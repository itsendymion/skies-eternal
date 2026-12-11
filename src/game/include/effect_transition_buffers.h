/*
 * EffectTransitionBuffers: what effect_transition_buffers points at.
 * The effect transition's record block (one 0xBB1C-byte allocation with 0xB4-byte pieces)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto effect_transition_buffers itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_EFFECT_TRANSITION_BUFFERS_H
#define SKIES_EFFECT_TRANSITION_BUFFERS_H

#include "guest.h"

typedef struct EffectTransitionBuffers {
    unsigned char pad_00[0x54];
    GuestPtr shape;
    unsigned char pad_58[0xBAB0];
    int count;
    GuestPtr pieces;
    int field_BB10;
    int count_BB14;
    GuestPtr records;
} EffectTransitionBuffers;

_Static_assert(__builtin_offsetof(EffectTransitionBuffers, shape) == 0x54, "effect_transition_buffers +0x54");
_Static_assert(__builtin_offsetof(EffectTransitionBuffers, count) == 0xBB08, "effect_transition_buffers +0xBB08");
_Static_assert(__builtin_offsetof(EffectTransitionBuffers, pieces) == 0xBB0C, "effect_transition_buffers +0xBB0C");
_Static_assert(__builtin_offsetof(EffectTransitionBuffers, field_BB10) == 0xBB10, "effect_transition_buffers +0xBB10");
_Static_assert(__builtin_offsetof(EffectTransitionBuffers, count_BB14) == 0xBB14, "effect_transition_buffers +0xBB14");
_Static_assert(__builtin_offsetof(EffectTransitionBuffers, records) == 0xBB18, "effect_transition_buffers +0xBB18");

#endif
