#include "musyx_dspctrl_types.h"

typedef struct AdsrInfo {
    union {
        struct {
            s32 attack_time;
            s32 decay_time;
            u16 sustain_level;
            u16 release_time;
            s32 attack_scale;
            s32 decay_scale;
        } dls;
        struct {
            u16 attack_time;
            u16 decay_time;
            u16 sustain_level;
            u16 release_time;
        } linear;
    } data;
} AdsrInfo;

extern DspVoice *lbl_80347D8C;
extern u8 lbl_802FD2BC[];
extern u32 fn_8027A55C(s32 time_cents);

void fn_80283908(u32 voice, void *adsr_data, int mode_wide)
{ u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 sustain_level;
    AdsrInfo *adsr = (AdsrInfo *)adsr_data;

    switch (mode) {
    case 0:
        lbl_80347D8C[voice].adsr.mode = 0;
        lbl_80347D8C[voice].adsr.data.linear.attack_time = adsr->data.linear.attack_time;
        lbl_80347D8C[voice].adsr.data.linear.decay_time = adsr->data.linear.decay_time;
        sustain_level = adsr->data.linear.sustain_level << 3;
        if (sustain_level > 0x7FFF) {
            sustain_level = 0x7FFF;
        }
        lbl_80347D8C[voice].adsr.data.linear.sustain_level = sustain_level;
        lbl_80347D8C[voice].adsr.data.linear.release_time = adsr->data.linear.release_time;
        break;

    case 1:
    case 2:
        lbl_80347D8C[voice].adsr.mode = 1;
        lbl_80347D8C[voice].adsr.data.dls.attack_mode = 0;
        if (mode == 1) {
            lbl_80347D8C[voice].adsr.data.dls.attack_time =
                fn_8027A55C(adsr->data.dls.attack_time) & 0xFFFF;
            lbl_80347D8C[voice].adsr.data.dls.decay_time =
                fn_8027A55C(adsr->data.dls.decay_time) & 0xFFFF;
            sustain_level = adsr->data.dls.sustain_level >> 2;
            if (sustain_level > 0x3FF) {
                sustain_level = 0x3FF;
            }
            lbl_80347D8C[voice].adsr.data.dls.sustain_level =
                193 - lbl_802FD2BC[sustain_level];
        } else {
            lbl_80347D8C[voice].adsr.data.dls.attack_time =
                adsr->data.dls.attack_time & 0xFFFF;
            lbl_80347D8C[voice].adsr.data.dls.decay_time =
                adsr->data.dls.decay_time & 0xFFFF;
            lbl_80347D8C[voice].adsr.data.dls.sustain_level = adsr->data.dls.sustain_level;
        }
        lbl_80347D8C[voice].adsr.data.dls.release_time = adsr->data.dls.release_time;
    }

    lbl_80347D8C[voice].changed[0] |= 0x10;
}
