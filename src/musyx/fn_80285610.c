/*
 * Override for src/matching/fn_80285610.c (MusyX sndAuxCallbackReverbHI): the
 * reverb's work area is host storage keyed by the retail struct (musyx_aux.h), and
 * the buffer arguments are host pointers. MusyX passes SND_AUX_INFO, whose buffer
 * update holds three s32 pointers (salHandleAuxProcessing, fn_8027F21C); the
 * decomp's u32 fields would truncate them on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * For reason 0 (a buffer update), runs the reverb over the left, right and surround
 * buffers unless tempDisableFX (+0x1C4) is set. Other reasons do nothing.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_aux.h"

typedef struct {
    s32 *field_0;
    s32 *field_4;
    s32 *field_8;
} Struct80285610Args;

typedef struct {
    unsigned char pad_000[0x1c4];
    unsigned char field_1c4;
} Struct80285610State;

extern void fn_802864E4(s32 *arg0, s32 *arg1, s32 *arg2, ReverbHiWork *arg3);

void fn_80285610(int arg0_wide, Struct80285610Args *arg1, Struct80285610State *arg2) {
    u8 arg0 = (u8)arg0_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (arg0) {
    case 0:
        if (arg2->field_1c4 == 0) {
            fn_802864E4(arg1->field_0, arg1->field_4, arg1->field_8,
                        (ReverbHiWork *)skies_musyx_aux_work(arg2, sizeof(ReverbHiWork)));
        }
        break;
    case 1:
        break;
    default:
        break;
    }
}
