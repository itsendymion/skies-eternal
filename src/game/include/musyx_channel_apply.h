/*
 * MusyX's controller-select macro commands (SelectSource and its thirteen callers,
 * mcmdVolumeSelect .. mcmdTremoloSelect) on a host synth voice, for the overrides
 * of fn_8027556C .. fn_8027619C. It replaces the decomp's include/channel_apply_inline.h,
 * whose ChannelApplyState views the voice at retail offsets: cFlags at +0x114,
 * midiDirtyFlags at +0x214 and the CTRL_DEST inputs from +0x218 in 0x24 steps.
 *
 * The voice comes from the synth voice array lbl_80347CB0, which has the host
 * layout of SYNTH_VOICE (MusyxSynthVoice, 0x480 bytes): its pointers are 8 bytes,
 * so cFlags is at +0x190, midiDirtyFlags at +0x290 and the inputs start at +0x294.
 * Each override passes the input it selects by member instead of by offset.
 */

#ifndef SKIES_MUSYX_CHANNEL_APPLY_H
#define SKIES_MUSYX_CHANNEL_APPLY_H

#include "musyx_synth_voice_full_types.h"

typedef MusyxS8 ChannelApplyS8;
typedef MusyxU8 ChannelApplyU8;
typedef MusyxS32 ChannelApplyS32;
typedef MusyxU32 ChannelApplyU32;
typedef MusyxU64 ChannelApplyU64;

typedef struct ChannelApplyCommand {
    ChannelApplyU32 word_00;
    ChannelApplyU32 word_04;
} ChannelApplyCommand;

_Static_assert(sizeof(MusyxSynthVoice) == 0x480, "host SYNTH_VOICE");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, prefix.controlFlags) == 0x190,
               "host SYNTH_VOICE.cFlags");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, midiDirtyFlags) == 0x290,
               "host SYNTH_VOICE.midiDirtyFlags");
_Static_assert(__builtin_offsetof(MusyxSynthVoice, inputVolume) == 0x294,
               "host SYNTH_VOICE.inpVolume");
_Static_assert(sizeof(MusyxControlDestinationFull) == 0x24, "CTRL_DEST");

/* inpAddCtrl */
extern void fn_8028216C(void *channel, ChannelApplyU8 input_kind,
                        ChannelApplyS32 position, ChannelApplyU32 selector,
                        ChannelApplyU32 enabled);

static inline void apply_channel(MusyxSynthVoice *state,
                                 ChannelApplyCommand *command,
                                 ChannelApplyU64 channel_mask,
                                 MusyxControlDestinationFull *channel,
                                 ChannelApplyU32 dirty)
{
    ChannelApplyU64 active = state->prefix.controlFlags;
    ChannelApplyU32 selector;
    ChannelApplyU32 word;
    ChannelApplyS32 position;
    ChannelApplyU32 enabled;

    if ((active & channel_mask) == 0) {
        selector = 0;
        active |= channel_mask;
        state->prefix.controlFlags = active;
    } else {
        selector = command->word_04 & 0xffU;
    }

    word = command->word_00;
    position = (ChannelApplyS32)(word & 0xFFFF0000U) / 100;
    if (position < 0) {
        position -= ((ChannelApplyS8)(command->word_04 >> 16) << 8) / 100;
    } else {
        position += ((ChannelApplyS8)(command->word_04 >> 16) << 8) / 100;
    }

    enabled = ((ChannelApplyU8)(command->word_04 >> 8) != 0);
    fn_8028216C(channel, (ChannelApplyU8)(word >> 8), position, selector,
                (ChannelApplyU8)enabled);
    state->midiDirtyFlags |= dirty;
}

#endif
