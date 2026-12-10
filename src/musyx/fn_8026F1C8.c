/*
 * Override for src/matching/fn_8026F1C8.c (MusyX SetupVolumeAndPan): writes the stream's
 * mix bytes by member on the host stream entry (StreamInfo, src/game/include/musyx_stream.h).
 * Retail takes a byte pointer and writes them at retail offsets (vol +0x59, pan +0x5A,
 * span +0x5B, auxa +0x5C, auxb +0x5D, orgPan +0x5E, orgSPan +0x5F); its caller,
 * sndStreamMixParameterEx (fn_8026FED4), passes an entry of the stream table
 * lbl_8032C730, which has the host layout (vol +0x61 .. orgSPan +0x67).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Records the requested pan and surround pan as the stream's originals, adjusts them for
 * the output mode (synth flags lbl_80347CAC: mono, flag 1, forces pan 0x40 and no
 * surround; without surround output, flag 2, the surround pan is dropped), then stores
 * volume, pan, surround pan and the two aux sends.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_stream.h"

_Static_assert(__builtin_offsetof(StreamInfo, volume) == 0x61, "host STREAM_INFO.vol");
_Static_assert(__builtin_offsetof(StreamInfo, originalSurroundPan) == 0x67,
               "host STREAM_INFO.orgSPan");

extern u32 lbl_80347CAC;

void fn_8026F1C8(u8 *arg0, int arg1_wide, int arg2_wide, int arg3_wide, int arg4_wide, int arg5_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    u8 arg1 = (u8)arg1_wide;
    u8 arg2 = (u8)arg2_wide;
    u8 arg3 = (u8)arg3_wide;
    u8 arg4 = (u8)arg4_wide;
    u8 arg5 = (u8)arg5_wide;
    StreamInfo *stream = (StreamInfo *)arg0;
    u32 flags;

    stream->originalPan = arg2;
    stream->originalSurroundPan = arg3;
    flags = lbl_80347CAC;
    if (flags & 1) {
        arg2 = 0x40;
        arg3 = 0;
    } else if (!(flags & 2)) {
        arg3 = 0;
    }
    stream->volume = arg1;
    stream->pan = arg2;
    stream->surroundPan = arg3;
    stream->auxiliaryA = arg4;
    stream->auxiliaryB = arg5;
}
