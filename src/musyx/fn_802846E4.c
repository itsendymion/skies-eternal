/*
 * Override for src/matching/fn_802846E4.c (MusyX aramInit): the same steps
 * through the host ARAM layer. See musyx_aram.h.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Uploads 640 zeroed samples to the start of the usable ARAM (the zero buffer
 * voices play from), sets the upload cursor after it and the limit to `length`
 * bytes past the base (at most the ARAM size), clears the upload callback and
 * resets the stream allocator (fn_80284DC8).
 */

#include "musyx_aram.h"

extern u32 lbl_80347DE0;
extern u32 lbl_80347DE4;
extern void *(*lbl_80347DD8)(u32, u32);
extern u32 fn_802421B8(void);
extern u32 fn_802421C0(void);
extern void DCFlushRange(void *address, u32 length);
extern void *fn_802855BC(u32 size);
extern void fn_802855E4(void *memory);
extern void fn_80284DC8(void);

void fn_802846E4(u32 length)
{
    s16 *zeros;
    u32 i;
    u32 base;

    base = fn_802421B8();
    zeros = (s16 *)fn_802855BC(sizeof(s16) * 640);
    for (i = 0; i < 640; ++i) {
        zeros[i] = 0;
    }
    DCFlushRange(zeros, sizeof(s16) * 640);
    skies_aram_pending = 0;
    fn_802844F0(zeros, base, sizeof(s16) * 640, 0, 0, 0);
    fn_802855E4(zeros);

    lbl_80347DE4 = base + length;
    if (lbl_80347DE4 > fn_802421C0()) {
        lbl_80347DE4 = fn_802421C0();
    }
    lbl_80347DE0 = base + sizeof(s16) * 640;
    lbl_80347DD8 = 0;
    fn_80284DC8();
}
