/*
 * PartyGaugeAnimator: the record at party_gauge_animator.
 * The party HUD's shared gauge animator (battle_gauge_animate_value)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto party_gauge_animator itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_PARTY_GAUGE_ANIMATOR_H
#define SKIES_PARTY_GAUGE_ANIMATOR_H

typedef struct PartyGaugeAnimator {
    int state_00;
    float total;
    float value_08;
    float count;
    float field_10;
} PartyGaugeAnimator;

_Static_assert(__builtin_offsetof(PartyGaugeAnimator, state_00) == 0x0, "party_gauge_animator +0x0");
_Static_assert(__builtin_offsetof(PartyGaugeAnimator, total) == 0x4, "party_gauge_animator +0x4");
_Static_assert(__builtin_offsetof(PartyGaugeAnimator, value_08) == 0x8, "party_gauge_animator +0x8");
_Static_assert(__builtin_offsetof(PartyGaugeAnimator, count) == 0xC, "party_gauge_animator +0xC");
_Static_assert(__builtin_offsetof(PartyGaugeAnimator, field_10) == 0x10, "party_gauge_animator +0x10");

#endif
