/*
 * Override for src/matching/fn_802849F4.c (MusyX aramStoreData): uploads `src`
 * to the ARAM cursor and returns the ARAM address it went to, as retail does
 * (an ARAM offset in a pointer-typed return). See musyx_aram.h.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Retail can route the upload through a callback (lbl_80347DD8) that takes the
 * source as a u32. Only aramInit writes that callback, and it writes 0, so the
 * host keeps the direct path and stops if the callback is ever set.
 */

#include "musyx_aram.h"

extern u32 lbl_80347DE0;
extern void *(*lbl_80347DD8)(u32, u32);
extern void DCFlushRange(void *address, u32 length);

void *fn_802849F4(void *src, u32 length)
{
    u32 address;

    length = (length + 31) & ~31u;
    address = lbl_80347DE0;
    if (lbl_80347DD8 != 0) {
        skies_trap("fn_802849F4 (ARAM upload callback)");
    }
    DCFlushRange(src, length);
    fn_802844F0(src, lbl_80347DE0, length, 0, 0, 0);
    lbl_80347DE0 += length;
    return (void *)(__UINTPTR_TYPE__)address;
}
