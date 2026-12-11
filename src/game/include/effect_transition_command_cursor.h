/*
 * EffectTransitionCommandCursor: what effect_transition_command_cursor points at.
 * The next command of the battle-start transition's list (a host pointer; the list is retail data), 0 once it ended
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto effect_transition_command_cursor itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_EFFECT_TRANSITION_COMMAND_CURSOR_H
#define SKIES_EFFECT_TRANSITION_COMMAND_CURSOR_H

#include "guest.h"

typedef struct EffectTransitionCommandCursor {
    short delay;
    short kind;
    short slot;
    short value_06;
    GuestPtr data_08;
} EffectTransitionCommandCursor;

_Static_assert(__builtin_offsetof(EffectTransitionCommandCursor, delay) == 0x0, "effect_transition_command_cursor +0x0");
_Static_assert(__builtin_offsetof(EffectTransitionCommandCursor, kind) == 0x2, "effect_transition_command_cursor +0x2");
_Static_assert(__builtin_offsetof(EffectTransitionCommandCursor, slot) == 0x4, "effect_transition_command_cursor +0x4");
_Static_assert(__builtin_offsetof(EffectTransitionCommandCursor, value_06) == 0x6, "effect_transition_command_cursor +0x6");
_Static_assert(__builtin_offsetof(EffectTransitionCommandCursor, data_08) == 0x8, "effect_transition_command_cursor +0x8");

#endif
