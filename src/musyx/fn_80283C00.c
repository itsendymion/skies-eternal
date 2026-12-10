/*
 * Override for src/matching/fn_80283C00.c (MusyX hwSetSRCType and
 * hwSetPolyPhaseFilter): indexes the voice array as host DspVoice records. Retail
 * views dspVoice (lbl_80347D8C) as 0xF4-byte records with the changed word at +0x24
 * and the source type and coefficient selections at +0xCC/+0xCE; the array has the
 * host layout of DSPvoice, so those stores landed in other voices' fields. Declares
 * the two selection tables as the u16[4] they are, where the decomp's u16 scalars
 * left their entries past the first in retail byte order on the host (coefSelect 1
 * read as 0x100).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * fn_80283C00 sets DSP voice `index`'s sample-rate converter type from the table at
 * lbl_803469E0 and marks it changed (0x100); fn_80283C2C sets its polyphase filter
 * coefficients from lbl_803469E8 and marks it changed (0x80).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;
/* Four selections each (symbols.txt: 8 bytes), indexed by the selector; declared as
 * arrays so the retail data loader swaps every entry, not only the first. */
extern u16 lbl_803469E0[4];
extern u16 lbl_803469E8[4];

/*
 * fn_80283C00: MusyX hwSetSRCType: sets a DSP voice's sample-rate converter type.
 *
 * Game: part of how every synth voice is set up to play (sound effects and music).
 * In: index, the voice; selector_wide (narrowed to u8), into lbl_803469E0.
 * Out: nothing.
 * Side effects: writes the voice's SRC type and sets changed bit 0x100.
 * Confirmed: read from code. Its u16[4] tables were swapped only in their first entry; the
 *   neighbour fn_80283C2C (hwSetPolyPhaseFilter, lbl_803469E8) read coefSelect 1 as 0x100 (top
 *   octave 6.7 dB low against Dolphin; PR #51, decision 0006).
 */
void fn_80283C00(int index, int selector_wide) {
    u8 selector = (u8)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    DspVoice *record;

    record = &lbl_80347D8C[index];
    record->source_type_select = lbl_803469E0[selector];
    record->changed[0] |= 0x100;
}

void fn_80283C2C(int index, int selector_wide) {
    u8 selector = (u8)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    DspVoice *record;

    record = &lbl_80347D8C[index];
    record->source_coefficient_select = lbl_803469E8[selector];
    record->changed[0] |= 0x80;
}
