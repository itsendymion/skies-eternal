/*
 * Override for src/matching/fn_8026F20C.c (MusyX streamOutputModeChanged): walks the
 * stream table as host StreamInfo entries (src/game/include/musyx_stream.h). Retail views
 * streamInfo (lbl_8032C730) as 0x64-byte entries with the voice at +0x4C and the
 * mix bytes at +0x59..+0x5F; the table has the host layout (0x70-byte entries, voice
 * at +0x54, mix bytes at +0x61..+0x67).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Under the audio lock, for each active stream among the synth's voices (synthInfo
 * byte +0x210), restores pan and surround pan from their originals, forces them for
 * mono (synth flag 1: pan 0x40, no surround) or drops surround unless flag 2 is set,
 * and, unless the stream is stopping (state 3), re-sends its volume to the hardware
 * (hwSetVolume fn_80283CB4).
 */

#include "musyx_stream.h"

typedef float f32;

extern u8 lbl_8032B388[];
extern u32 lbl_80347CAC;

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern void fn_80283CB4(u32 arg0, u32 arg1, u32 arg2, u32 arg3, f32 arg4, f32 arg5, f32 arg6);

void fn_8026F20C(void) {
    u32 flags;
    u8 value0;
    u8 value1;

    fn_80285544();

    {
        u32 i = 0;

        while (i < lbl_8032B388[0x210]) {
            StreamInfo *entry = &lbl_8032C730[i];
            if (entry->state != 0) {
                value0 = entry->originalPan;
                flags = lbl_80347CAC;
                entry->pan = value0;
                value1 = entry->originalSurroundPan;
                entry->surroundPan = value1;

                if (flags & 1) {
                    entry->pan = 0x40;
                    entry->surroundPan = 0;
                } else if (!(flags & 2)) {
                    entry->surroundPan = 0;
                }

                if (entry->state != 3) {
                    fn_80283CB4(entry->voice, 0, entry->pan << 16, entry->surroundPan << 16,
                                 0.007874016f * (f32)entry->volume,
                                 0.007874016f * (f32)entry->auxiliaryA,
                                 0.007874016f * (f32)entry->auxiliaryB);
                }
            }
            i++;
        }
    }

    fn_8028550C();
}
