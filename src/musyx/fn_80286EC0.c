/*
 * Override for src/matching/fn_80286EC0.c (MusyX sndAuxCallbackShutdownChorus): the
 * chorus's work area is host storage keyed by the retail struct (musyx_aux.h), since
 * on a 64-bit host ChorusWork outgrows its 0x90 bytes; after freeing the history
 * the storage is released.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Frees the history buffer (work.last_left[0], the record's first word on the
 * console) and returns 1.
 */

#include "musyx_aux.h"

extern void fn_802855E4(void* allocation);

int fn_80286EC0(void** record) {
    Chorus *chorus = skies_musyx_aux_work(record, sizeof(Chorus));
    fn_802855E4(chorus->work.last_left[0]);
    skies_musyx_aux_release(record);
    return 1;
}
