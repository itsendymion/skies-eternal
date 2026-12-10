/*
 * Override for src/matching/fn_8028566C.c (MusyX sndAuxCallbackUpdateSettingsReverbHI):
 * the reverb's work area is host storage keyed by the retail struct (musyx_aux.h),
 * since on a 64-bit host ReverbHiWork outgrows its 0x1C4 bytes.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Sets tempDisableFX so the aux callback skips the reverb, rebuilds it from the six
 * parameters at +0x1C8, clears tempDisableFX and returns 1.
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
} Struct8028566C;

_Static_assert(sizeof(Struct8028566C) == 0x1E0, "reverb HI keeps its retail size");

extern void fn_80285C34(ReverbHiWork *arg0, float arg1, float arg2, float arg3, float arg4, float arg5, float arg6);

int fn_8028566C(Struct8028566C *arg0) {
    arg0->field_1c4 = 1;
    fn_80285C34(
        (ReverbHiWork *)skies_musyx_aux_work(arg0, sizeof(ReverbHiWork)),
        arg0->field_1c8,
        arg0->field_1d0,
        arg0->field_1cc,
        arg0->field_1d4,
        arg0->field_1d8,
        arg0->field_1dc);
    arg0->field_1c4 = 0;
    return 1;
}
