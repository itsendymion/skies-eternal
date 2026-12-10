/*
 * Override for src/matching/fn_80283FA0.c (MusyX hwSetAUXProcessingCallbacks): the
 * callbacks and their user words are stored as host pointers in the studio's own
 * fields. Retail takes them as u32 and stores them at retail offsets (+0xAC..+0xB8,
 * 0xBC stride); the studio table lbl_8033A598 has a host layout (DspStudio holds
 * pointers), so that wrote truncated values into other fields.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Records studio `index`'s aux A and aux B processing callbacks and user words, which
 * the DSP frame (fn_8027F21C) calls.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_dspctrl_types.h"

void fn_80283FA0(int index_wide, AuxCallback aux_a, void *user_a, AuxCallback aux_b, void *user_b)
{
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    DspStudio *studio = &lbl_8033A598[index];

    studio->aux_a_handler = aux_a;
    studio->aux_a_user = user_a;
    studio->aux_b_handler = aux_b;
    studio->aux_b_user = user_b;
}
