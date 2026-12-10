#include "musyx_dspctrl_types.h"

extern u8 lbl_80347DC4;
extern u8 lbl_80347DC6;

extern void DCFlushRangeNoSync(void *address, u32 length);

void fn_8027F21C(void)
{
    u8 studio_index;
    s32 *work;
    DspStudio *studio;
    AuxInfo info;

    studio = &lbl_8033A598[0];
    for (studio_index = 0; studio_index < lbl_80347DC4; ++studio_index, ++studio) {
        if (studio->state != 1) {
            continue;
        }

        if (studio->aux_a_handler != 0) {
            work = studio->aux_a_buffer[(lbl_80347DC6 + 2) % 3];
            info.data.buffer_update.left = work;
            info.data.buffer_update.right = work + 0xA0;
            info.data.buffer_update.surround = work + 0x140;
            studio->aux_a_handler(0, &info, studio->aux_a_user);
            DCFlushRangeNoSync(work, 0x780);
        }

        if (studio->type == 0 && studio->aux_b_handler != 0) {
            work = studio->aux_b_buffer[(lbl_80347DC6 + 2) % 3];
            info.data.buffer_update.left = work;
            info.data.buffer_update.right = work + 0xA0;
            info.data.buffer_update.surround = work + 0x140;
            studio->aux_b_handler(0, &info, studio->aux_b_user);
            DCFlushRangeNoSync(work, 0x780);
        }
    }
}
