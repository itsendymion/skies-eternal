/*
 * Override for src/matching/fn_80285704.c (MusyX sndAuxCallbackShutdownReverbHI):
 * the reverb's work area is host storage keyed by the retail struct (musyx_aux.h),
 * since on a 64-bit host ReverbHiWork outgrows its 0x1C4 bytes; after freeing its
 * delay lines the storage is released.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Frees the reverb's delay lines through fn_802865C4 and returns 1.
 */

#include "musyx_aux.h"

extern void fn_802865C4(void *reverb);

int fn_80285704(void *reverb) {
    fn_802865C4(skies_musyx_aux_work(reverb, sizeof(ReverbHiWork)));
    skies_musyx_aux_release(reverb);
    return 1;
}
