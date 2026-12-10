/*
 * Override for src/matching/fn_802856C4.c (MusyX sndAuxCallbackPrepareReverbHI):
 * the reverb's work area moves to host storage keyed by the retail struct
 * (musyx_aux.h), since on a 64-bit host ReverbHiWork outgrows its 0x1C4 bytes and
 * would overlap the parameters the sound manager writes after it.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Clears tempDisableFX and builds the reverb from the six parameters at +0x1C8
 * (coloration, time at +0x1D0, mix at +0x1CC, damping, pre-delay, crosstalk).
 */

#include "musyx_aux.h"

typedef struct {
    unsigned char pad_000[0x1c4];
    unsigned char field_1c4;
    unsigned char pad_1c5[3];
    float field_1c8;
    float field_1cc;
    float field_1d0;
    float field_1d4;
    float field_1d8;
    float field_1dc;
} Struct802856C4;

_Static_assert(sizeof(Struct802856C4) == 0x1E0, "reverb HI keeps its retail size");

extern void fn_80285728(ReverbHiWork *arg0, float arg1, float arg2, float arg3, float arg4, float arg5, float arg6);

void fn_802856C4(Struct802856C4 *arg0) {
    arg0->field_1c4 = 0;
    fn_80285728(
        (ReverbHiWork *)skies_musyx_aux_work(arg0, sizeof(ReverbHiWork)),
        arg0->field_1c8,
        arg0->field_1d0,
        arg0->field_1cc,
        arg0->field_1d4,
        arg0->field_1d8,
        arg0->field_1dc);
}
