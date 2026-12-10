#include "musyx_dspctrl_types.h"

void fn_8027C814(s32 *dsp_start, s16 *dsp_delta, s32 *host_sum)
{
    if (*host_sum <= -160) {
        *dsp_delta = (*host_sum <= -3200) ? 0x14 : (s16)(-*host_sum / 160);
    } else if (*host_sum >= 160) {
        *dsp_delta = (*host_sum >= 3200) ? -0x14 : (s16)(-*host_sum / 160);
    } else {
        *dsp_delta = 0;
    }

    *dsp_start = *host_sum;
    *host_sum += *dsp_delta * 160;
}
