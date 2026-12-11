/*
 * EffectTransitionScatterParams: what effect_transition_scatter_params points at.
 * The parameters of the transition's last scatter-speed command (target speed, angular rate), 0 when it has none
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto effect_transition_scatter_params itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_EFFECT_TRANSITION_SCATTER_PARAMS_H
#define SKIES_EFFECT_TRANSITION_SCATTER_PARAMS_H

typedef struct EffectTransitionScatterParams {
    float target_speed;
    float angular_rate;
    float deceleration;
    float lift_rate;
    float range;
    unsigned char pad_14[0x8];
    short ramp_duration;
    unsigned char tail_1E[0x2];
} EffectTransitionScatterParams;

_Static_assert(__builtin_offsetof(EffectTransitionScatterParams, target_speed) == 0x0, "effect_transition_scatter_params +0x0");
_Static_assert(__builtin_offsetof(EffectTransitionScatterParams, angular_rate) == 0x4, "effect_transition_scatter_params +0x4");
_Static_assert(__builtin_offsetof(EffectTransitionScatterParams, deceleration) == 0x8, "effect_transition_scatter_params +0x8");
_Static_assert(__builtin_offsetof(EffectTransitionScatterParams, lift_rate) == 0xC, "effect_transition_scatter_params +0xC");
_Static_assert(__builtin_offsetof(EffectTransitionScatterParams, range) == 0x10, "effect_transition_scatter_params +0x10");
_Static_assert(__builtin_offsetof(EffectTransitionScatterParams, ramp_duration) == 0x1C, "effect_transition_scatter_params +0x1C");

#endif
