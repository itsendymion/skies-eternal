/*
 * Override for src/matching/fn_8028403C.c (MusyX hwRemoveInput): indexes the studio
 * table as host DspStudio records. Retail selects dspStudio (lbl_8033A598) + index *
 * 0xBC; the table has the host layout of DSPstudioinfo (0x118 bytes), so
 * salRemoveStudioInput received a pointer into the middle of another studio.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Removes the input `value` (a studio input description) from studio `index` through
 * salRemoveStudioInput (fn_8027F198).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_dspctrl_types.h"

extern void fn_8027F198(void* record, void* value);

void fn_8028403C(int index_wide, void* value) {
    unsigned char index = (unsigned char)index_wide; /* skies: narrowed on entry, as on PowerPC */
    fn_8027F198(&lbl_8033A598[index], value);
}
