/*
 * EffectTransitionNextVertexRecord: what effect_transition_next_vertex_record points at.
 * The next free vertex record in the transition's vertex record buffer
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto effect_transition_next_vertex_record itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_EFFECT_TRANSITION_NEXT_VERTEX_RECORD_H
#define SKIES_EFFECT_TRANSITION_NEXT_VERTEX_RECORD_H

#include "guest.h"

typedef struct EffectTransitionNextVertexRecord {
    unsigned short state_00;
    unsigned char pad_02[0x6];
    GuestPtr source;
    unsigned char pad_0C[0x80];
    float value_8C;
    float value_90;
    float value_94;
    float value_98;
    float value_9C;
    float value_A0;
    unsigned char tail_A4[0x10];
} EffectTransitionNextVertexRecord;

_Static_assert(__builtin_offsetof(EffectTransitionNextVertexRecord, state_00) == 0x0, "effect_transition_next_vertex_record +0x0");
_Static_assert(__builtin_offsetof(EffectTransitionNextVertexRecord, source) == 0x8, "effect_transition_next_vertex_record +0x8");
_Static_assert(__builtin_offsetof(EffectTransitionNextVertexRecord, value_8C) == 0x8C, "effect_transition_next_vertex_record +0x8C");
_Static_assert(__builtin_offsetof(EffectTransitionNextVertexRecord, value_90) == 0x90, "effect_transition_next_vertex_record +0x90");
_Static_assert(__builtin_offsetof(EffectTransitionNextVertexRecord, value_94) == 0x94, "effect_transition_next_vertex_record +0x94");
_Static_assert(__builtin_offsetof(EffectTransitionNextVertexRecord, value_98) == 0x98, "effect_transition_next_vertex_record +0x98");
_Static_assert(__builtin_offsetof(EffectTransitionNextVertexRecord, value_9C) == 0x9C, "effect_transition_next_vertex_record +0x9C");
_Static_assert(__builtin_offsetof(EffectTransitionNextVertexRecord, value_A0) == 0xA0, "effect_transition_next_vertex_record +0xA0");

#endif
