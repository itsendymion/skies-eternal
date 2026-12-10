#include "musyx_dspctrl_types.h"

extern void *lbl_80347D78;
extern void *lbl_80347D80;
extern void *lbl_80347D84;
extern void *lbl_80347D88;
extern DspVoice *lbl_80347D8C;
extern u8 lbl_80347DC4;
extern u8 lbl_80347DC5;

extern void fn_802855E4(void *allocation);

u32 fn_8027C414(void)
{
    u8 index;

    fn_802855E4(lbl_80347D80);

    for (index = 0; index < lbl_80347DC5; ++index) {
        fn_802855E4(lbl_80347D8C[index].parameter_block);
        fn_802855E4(lbl_80347D8C[index].patch_data);
    }

    for (index = 0; index < lbl_80347DC4; ++index) {
        fn_802855E4(lbl_8033A598[index].parameter_block);
        fn_802855E4(lbl_8033A598[index].main_buffer[0]);
    }

    fn_802855E4(lbl_80347D88);
    fn_802855E4(lbl_80347D8C);
    fn_802855E4(lbl_80347D84);
    fn_802855E4(lbl_80347D78);
    return 1;
}
