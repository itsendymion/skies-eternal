#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;

u32 fn_80284070(u32 voice)
{
    u32 position;
    u32 offset;

    if (lbl_80347D8C[voice].state != 2) {
        return 0;
    }

    switch (lbl_80347D8C[voice].sample_info.compression_type) {
    case 0:
    case 1:
    case 4:
    case 5:
        position = ((lbl_80347D8C[voice].current_address -
                     (u32)(__UINTPTR_TYPE__)lbl_80347D8C[voice].sample_info.address * 2) /
                    16) *
                   14;
        offset = lbl_80347D8C[voice].current_address & 0xF;
        if (offset >= 2) {
            position += offset - 2;
        }
        break;
    case 3:
        position = lbl_80347D8C[voice].current_address -
                   (u32)(__UINTPTR_TYPE__)lbl_80347D8C[voice].sample_info.address;
        break;
    case 2:
        position = lbl_80347D8C[voice].current_address -
                   ((u32)(__UINTPTR_TYPE__)lbl_80347D8C[voice].sample_info.address / 2);
        break;
    }

    return position;
}
