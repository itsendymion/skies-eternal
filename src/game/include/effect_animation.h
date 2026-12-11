/*
 * EffectAnimation: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_EFFECT_ANIMATION_H
#define SKIES_EFFECT_ANIMATION_H

typedef struct EffectAnimation {
    unsigned int pad_00;
    unsigned int frame_count_04;
} EffectAnimation;

_Static_assert(__builtin_offsetof(EffectAnimation, pad_00) == 0x0, "EffectAnimation +0x0");
_Static_assert(__builtin_offsetof(EffectAnimation, frame_count_04) == 0x4, "EffectAnimation +0x4");

#endif
