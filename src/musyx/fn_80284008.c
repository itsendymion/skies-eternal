/*
 * Override for src/matching/fn_80284008.c (MusyX hwAddInput): indexes the studio table
 * as host DspStudio records. Retail selects dspStudio (lbl_8033A598) + index * 0xBC;
 * the table has the host layout of DSPstudioinfo (0x118 bytes), so salAddStudioInput
 * received a pointer into the middle of another studio.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Adds the input `value` (a studio input description) to studio `index` through
 * salAddStudioInput (fn_8027F0F0).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_dspctrl_types.h"

extern void fn_8027F0F0(void* record, void* value);

void fn_80284008(int index_wide, void* value) {
    unsigned char index = (unsigned char)index_wide; /* skies: narrowed on entry, as on PowerPC */
    fn_8027F0F0(&lbl_8033A598[index], value);
}
