#include "musyx_dspctrl_types.h"

u32 fn_8027F0F0(DspStudio *studio, StudioInputDescription *description)
{
    if (studio->input_count < 7) {
        studio->inputs[studio->input_count].studio = description->source_studio;
        studio->inputs[studio->input_count].volume =
            ((u16)description->volume << 8) | ((u16)description->volume << 1);
        studio->inputs[studio->input_count].volume_aux_a =
            ((u16)description->volume_aux_a << 8) | ((u16)description->volume_aux_a << 1);
        studio->inputs[studio->input_count].volume_aux_b =
            ((u16)description->volume_aux_b << 8) | ((u16)description->volume_aux_b << 1);
        studio->inputs[studio->input_count].description = description;
        ++studio->input_count;
        return 1;
    }

    return 0;
}
