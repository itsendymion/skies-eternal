/*
 * Override for src/matching/fn_80283B10.c (MusyX hwSetStreamLoopPS): indexes the voice
 * array as host DspVoice records. Retail stores the byte at dspVoice (lbl_80347D8C)
 * + index * 0xF4 + 0xA0; the array has the host layout of DSPvoice, so that wrote
 * into another voice's fields.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Sets the ADPCM loop predictor/scale DSP voice `index` uses for a streamed sample.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

void fn_80283B10(int index, int value_wide) {
    u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    lbl_80347D8C[index].stream_loop_predictor_scale = value;
}
