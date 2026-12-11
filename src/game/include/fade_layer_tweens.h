/*
 * FadeLayerTweens: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FADE_LAYER_TWEENS_H
#define SKIES_FADE_LAYER_TWEENS_H

typedef struct FadeLayerTweens {
    unsigned char pad_00[0x24];
    int steps;
    unsigned char pad_28[0x8];
    float second;
    float first;
    unsigned char pad_38[0x8];
    float fourth;
    float third;
    int mode;
} FadeLayerTweens;

_Static_assert(__builtin_offsetof(FadeLayerTweens, steps) == 0x24, "FadeLayerTweens +0x24");
_Static_assert(__builtin_offsetof(FadeLayerTweens, second) == 0x30, "FadeLayerTweens +0x30");
_Static_assert(__builtin_offsetof(FadeLayerTweens, first) == 0x34, "FadeLayerTweens +0x34");
_Static_assert(__builtin_offsetof(FadeLayerTweens, fourth) == 0x40, "FadeLayerTweens +0x40");
_Static_assert(__builtin_offsetof(FadeLayerTweens, third) == 0x44, "FadeLayerTweens +0x44");
_Static_assert(__builtin_offsetof(FadeLayerTweens, mode) == 0x48, "FadeLayerTweens +0x48");

#endif
