#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;
extern u8 lbl_80347DB8;

extern void fn_80283C00(u32 voice, int source_type);
extern void fn_80283C2C(u32 voice, int coefficient_select);
extern void fn_80283C58(u32 voice, int mode);

void fn_80283704(u32 voice, int sample_id_wide, void *sample_info, u32 use_default_adsr,
                 u32 priority, u32 callback_user_value, u32 use_default_src, int itd_mode_wide)
{ u16 sample_id = (u16)sample_id_wide; u8 itd_mode = (u8)itd_mode_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 changed_index;
    u32 changed_break;

    changed_break = 0;
    for (changed_index = 0; changed_index <= lbl_80347DB8; ++changed_index) {
        changed_break |= lbl_80347D8C[voice].changed[changed_index] & 0x20;
        lbl_80347D8C[voice].changed[changed_index] = 0;
    }

    lbl_80347D8C[voice].changed[0] = changed_break;
    lbl_80347D8C[voice].priority = priority;
    lbl_80347D8C[voice].message_callback_user_value = callback_user_value;
    lbl_80347D8C[voice].flags = 0;
    lbl_80347D8C[voice].sample_id = sample_id;
    lbl_80347D8C[voice].sample_info = *(SampleInfo *)sample_info;

    if (use_default_adsr != 0) {
        lbl_80347D8C[voice].adsr.mode = 0;
        lbl_80347D8C[voice].adsr.data.dls.attack_time = 0;
        lbl_80347D8C[voice].adsr.data.dls.decay_time = 0;
        lbl_80347D8C[voice].adsr.data.dls.sustain_level = 0x7FFF;
        lbl_80347D8C[voice].adsr.data.dls.release_time = 0;
    }

    lbl_80347D8C[voice].last_update.pitch = 0xFF;
    lbl_80347D8C[voice].last_update.volume = 0xFF;
    lbl_80347D8C[voice].last_update.volume_aux_a = 0xFF;
    lbl_80347D8C[voice].last_update.volume_aux_b = 0xFF;

    if (use_default_src != 0) {
        fn_80283C00(voice, 0);
        fn_80283C2C(voice, 1);
    }

    fn_80283C58(voice, itd_mode);
}
