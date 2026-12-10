#include "musyx_dspctrl_types.h"

extern void *memset(void *destination, int value, u32 length);
extern void DCFlushRangeNoSync(void *address, u32 length);

void fn_8027C4F4(int studio_wide, u32 is_master, s32 type)
{ u8 studio = (u8)studio_wide; /* skies: narrowed on entry, as on PowerPC */
    memset(lbl_8033A598[studio].main_buffer[0], 0, 0x3C00);
    DCFlushRangeNoSync(lbl_8033A598[studio].main_buffer[0], 0x3C00);

    memset(lbl_8033A598[studio].parameter_block, 0, 0x36);
    lbl_8033A598[studio].host_depop_sum.left =
        lbl_8033A598[studio].host_depop_sum.right =
            lbl_8033A598[studio].host_depop_sum.surround = 0;
    lbl_8033A598[studio].host_depop_sum.aux_a_left =
        lbl_8033A598[studio].host_depop_sum.aux_a_right =
            lbl_8033A598[studio].host_depop_sum.aux_a_surround = 0;
    lbl_8033A598[studio].host_depop_sum.aux_b_left =
        lbl_8033A598[studio].host_depop_sum.aux_b_right =
            lbl_8033A598[studio].host_depop_sum.aux_b_surround = 0;
    DCFlushRangeNoSync(lbl_8033A598[studio].parameter_block, 0x36);

    memset(lbl_8033A598[studio].aux_a_buffer[0], 0, 0x780);
    DCFlushRangeNoSync(lbl_8033A598[studio].aux_a_buffer[0], 0x780);
    memset(lbl_8033A598[studio].aux_b_buffer[0], 0, 0x780);
    DCFlushRangeNoSync(lbl_8033A598[studio].aux_b_buffer[0], 0x780);

    lbl_8033A598[studio].voice_root = 0;
    lbl_8033A598[studio].alien_voice_root = 0;
    lbl_8033A598[studio].state = 1;
    lbl_8033A598[studio].is_master = is_master;
    lbl_8033A598[studio].input_count = 0;
    lbl_8033A598[studio].type = type;
    lbl_8033A598[studio].aux_a_handler = lbl_8033A598[studio].aux_b_handler = 0;
}
