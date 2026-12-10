#include "musyx_dspctrl_types.h"

u32 fn_8027F198(DspStudio *studio, StudioInputDescription *description)
{
    s32 index;

    for (index = 0; index < studio->input_count; ++index) {
        if (studio->inputs[index].description == description) {
            for (; index <= studio->input_count - 2; ++index) {
                studio->inputs[index] = studio->inputs[index + 1];
            }

            --studio->input_count;
            return 1;
        }
    }

    return 0;
}
