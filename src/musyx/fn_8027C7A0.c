#include "musyx_dspctrl_types.h"

void fn_8027C7A0(DspVoice *voice)
{
    u32 old_low;
    u32 pitch;

    if (voice->sample_info.loop_length != 0) {
        return;
    }

    if (voice->parameter_block->source_select != 2) {
        pitch = voice->play_info.pitch << 5;
    } else {
        pitch = 0x200000;
    }

    old_low = voice->play_info.position_low;
    voice->play_info.position_low += pitch * 0x10000;

    if (old_low > voice->play_info.position_low) {
        voice->play_info.position_high += (pitch >> 16) + 1;
    } else {
        voice->play_info.position_high += pitch >> 16;
    }
}
