/*
 * EffectTransitionDrawContext: the record at effect_transition_draw_context.
 * The draw context the battle-start transition draws under (defaults with flag 0x100)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto effect_transition_draw_context itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_EFFECT_TRANSITION_DRAW_CONTEXT_H
#define SKIES_EFFECT_TRANSITION_DRAW_CONTEXT_H

typedef struct EffectTransitionDrawContext {
    unsigned char pad_00[0x8];
    unsigned int flags_08;
} EffectTransitionDrawContext;

_Static_assert(__builtin_offsetof(EffectTransitionDrawContext, flags_08) == 0x8, "effect_transition_draw_context +0x8");

#endif
