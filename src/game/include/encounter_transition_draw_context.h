/*
 * EncounterTransitionDrawContext: what encounter_transition_draw_context points at.
 * Pointer to the draw context the battle transition uses (always encounter_draw_context_record)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto encounter_transition_draw_context itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_ENCOUNTER_TRANSITION_DRAW_CONTEXT_H
#define SKIES_ENCOUNTER_TRANSITION_DRAW_CONTEXT_H

typedef struct EncounterTransitionDrawContext {
    unsigned char pad_00[0x8];
    unsigned int flags_08;
} EncounterTransitionDrawContext;

_Static_assert(__builtin_offsetof(EncounterTransitionDrawContext, flags_08) == 0x8, "encounter_transition_draw_context +0x8");

#endif
