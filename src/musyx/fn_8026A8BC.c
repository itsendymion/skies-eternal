/*
 * Override for src/matching/fn_8026A8BC.c (MusyX synthInitPortamento): reads and
 * writes the voice's portamento state by member on the host SYNTH_VOICE
 * (MusyxSynthVoice). Retail takes a byte pointer and uses retail offsets (cFlags +0x114,
 * lastNote +0x130, portType +0x131, portDuration +0x134, portCurPitch +0x138, portTime
 * +0x13C); the voice comes from the synth voice array lbl_80347CB0, which has the host
 * layout (cFlags +0x190, lastNote +0x1AC, portType +0x1AD, portDuration +0x1B0,
 * portCurPitch +0x1B4, portTime +0x1B8).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Unless cFlags bit 0x20000 is set, resets the glide: the portamento time becomes the
 * full duration, or 0 for portamento type 1 while cFlags bit 0x1000 is clear, and the
 * current portamento pitch becomes the last note (<< 16).
 */

#include "musyx_synth_voice_full_types.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;

_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.controlFlags) == 0x190,
               "host SYNTH_VOICE.cFlags");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, lastNote) == 0x1AC, "host SYNTH_VOICE.lastNote");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, portamentoTime) == 0x1B8,
               "host SYNTH_VOICE.portTime");

void fn_8026A8BC(MusyxSynthVoice *arg0) {
    u64 flags = arg0->prefix.controlFlags;
    if ((flags & 0x0000000000020000ULL) != 0) {
        return;
    }
    if (arg0->portamentoType == 1) {
        u32 mask = 0x1000;
        if ((flags & mask) == 0) {
            arg0->portamentoTime = 0;
        } else {
            arg0->portamentoTime = arg0->portamentoDuration;
        }
    } else {
        arg0->portamentoTime = arg0->portamentoDuration;
    }
    arg0->portamentoCurrentPitch = arg0->lastNote << 16;
}
