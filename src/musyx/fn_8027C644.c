/*
 * Override for src/matching/fn_8027C644.c (MusyX salDeactivateStudio): indexes the
 * studio table as host DspStudio records. Retail views dspStudio (lbl_8033A598) as
 * 0xBC-byte records with the state byte at +0x50; the table has the host layout of
 * DSPstudioinfo (0x118 bytes, state at +0x80), so that cleared a byte inside another
 * studio.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Marks studio `(u8)slot` inactive without clearing the rest of its record.
 */

#include "musyx_dspctrl_types.h"

void fn_8027C644(u32 slot) {
    lbl_8033A598[(u8)slot].state = 0;
}
