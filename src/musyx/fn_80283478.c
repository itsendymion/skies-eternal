#include "musyx_dspctrl_types.h"

extern u8 lbl_80347C80;
extern u8 lbl_80347DC6;
extern u8 lbl_80347DC7;
extern u8 lbl_80347DC5;
extern DspVoice *lbl_80347D8C;

extern void fn_8026ECC8(void);
extern void fn_8028557C(void);
extern void *fn_802852FC(void);
extern void fn_8028541C(void *destination);
extern void fn_8028559C(void);
extern void fn_8027F21C(void);
extern void fn_802836B8(int offset);
extern void fn_80269CA8(u32 delta_time);
extern void fn_8026C6AC(u32 delta_time);
extern void fn_80280AE4(void);
extern void fn_8026E41C(void);
extern void fn_8027B2C0(void);

void fn_80283478(void)
{
    u8 round;
    u8 changed_index;
    u8 voice_index;

    if (lbl_80347C80 == 0) {
        return;
    }

    fn_8026ECC8();
    fn_8028557C();
    fn_8028541C(fn_802852FC());
    fn_8028559C();

    fn_8028557C();
    fn_8027F21C();
    fn_8028559C();

    fn_8028557C();
    lbl_80347DC7 ^= 1;
    lbl_80347DC6 = (lbl_80347DC6 + 1) % 3;

    for (voice_index = 0; voice_index < lbl_80347DC5; ++voice_index) {
        for (changed_index = 0; changed_index < 5; ++changed_index) {
            lbl_80347D8C[voice_index].changed[changed_index] = 0;
        }
    }

    fn_8028559C();
    for (round = 0; round < 5; ++round) {
        fn_8028557C();
        fn_802836B8(round);
        fn_80269CA8(0x100);
        fn_8026C6AC(0x100);
        fn_8028559C();
    }

    fn_8028557C();
    fn_802836B8(0);
    fn_80280AE4();
    fn_8028559C();

    fn_8028557C();
    fn_8026E41C();
    fn_8028559C();

    fn_8028557C();
    fn_8027B2C0();
    fn_8028559C();
}
