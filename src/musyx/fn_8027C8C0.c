#include "musyx_dspctrl_types.h"

static inline void AddDepop(s32 *sum, int delta_wide)
{ s16 delta = (s16)delta_wide; /* skies: narrowed on entry, as on PowerPC */
    *sum += (int)delta;
    *sum = (*sum > 0x7FFFFF) ? 0x7FFFFF : (*sum < -0x7FFFFF ? -0x7FFFFF : *sum);
}

void fn_8027C8C0(DspStudio *studio, DspVoice *voice)
{
    DspParameterBlockPrefix *parameter_block;

    voice->post_break = 0;
    voice->parameter_block->state = 0;
    parameter_block = voice->parameter_block;
    AddDepop(&studio->host_depop_sum.left, parameter_block->depop.left);
    AddDepop(&studio->host_depop_sum.right, parameter_block->depop.right);

    if ((parameter_block->mixer_control & 0x04) != 0) {
        AddDepop(&studio->host_depop_sum.surround, parameter_block->depop.surround);
    }

    if ((parameter_block->mixer_control & 0x01) != 0) {
        AddDepop(&studio->host_depop_sum.aux_a_left, parameter_block->depop.aux_a_left);
        AddDepop(&studio->host_depop_sum.aux_a_right, parameter_block->depop.aux_a_right);

        if ((parameter_block->mixer_control & 0x14) != 0) {
            AddDepop(&studio->host_depop_sum.aux_a_surround,
                     parameter_block->depop.aux_a_surround);
        }
    }

    if ((parameter_block->mixer_control & 0x12) != 0) {
        AddDepop(&studio->host_depop_sum.aux_b_left, parameter_block->depop.aux_b_left);
        AddDepop(&studio->host_depop_sum.aux_b_right, parameter_block->depop.aux_b_right);

        if ((parameter_block->mixer_control & 0x04) != 0) {
            AddDepop(&studio->host_depop_sum.aux_b_surround,
                     parameter_block->depop.aux_b_surround);
        }
    }
}
