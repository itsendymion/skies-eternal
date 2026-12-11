#include "musyx_dspctrl_types.h"

extern DspVoice *lbl_80347D8C;
extern DspStudio lbl_8033A598[];
extern volatile const u16 lbl_802DAA18[];

extern void fn_8027F374(int volume_table, SalVolumeInfo *volume_info, float volume,
                        u32 pan, u32 surround_pan, float aux_a, float aux_b,
                        u32 use_itd, u32 use_dolby_pro_logic_2);

void fn_80283CB4(u32 voice_index, int volume_table_wide, float volume, u32 pan,
                 u32 surround_pan, float aux_a, float aux_b)
{ u8 volume_table = (u8)volume_table_wide; /* skies: narrowed on entry, as on PowerPC */
    SalVolumeInfo volume_info;
    u16 left;
    u16 right;
    u16 surround;
    DspVoice *voice = &lbl_80347D8C[voice_index];

    if (volume >= 1.0f) {
        volume = 1.0f;
    }

    if (aux_a >= 1.0f) {
        aux_a = 1.0f;
    }

    if (aux_b >= 1.0f) {
        aux_b = 1.0f;
    }

    fn_8027F374(volume_table, &volume_info, volume, pan, surround_pan, aux_a, aux_b,
                (voice->flags & 0x80000000) != 0,
                lbl_8033A598[voice->studio].type == 1);

    left = 32767.0f * volume_info.volume_left;
    right = 32767.0f * volume_info.volume_right;
    surround = 32767.0f * volume_info.volume_surround;

    if (voice->last_update.volume == 0xFF || voice->volume_left != left ||
        voice->volume_right != right || voice->volume_surround != surround) {
        voice->volume_left = left;
        voice->volume_right = right;
        voice->volume_surround = surround;
        voice->changed[0] |= 1;
        voice->last_update.volume = 0;
    }

    left = 32767.0f * volume_info.volume_aux_a_left;
    right = 32767.0f * volume_info.volume_aux_a_right;
    surround = 32767.0f * volume_info.volume_aux_a_surround;

    if (voice->last_update.volume_aux_a == 0xFF || voice->volume_aux_a_left != left ||
        voice->volume_aux_a_right != right || voice->volume_aux_a_surround != surround) {
        voice->volume_aux_a_left = left;
        voice->volume_aux_a_right = right;
        voice->volume_aux_a_surround = surround;
        voice->changed[0] |= 2;
        voice->last_update.volume_aux_a = 0;
    }

    left = 32767.0f * volume_info.volume_aux_b_left;
    right = 32767.0f * volume_info.volume_aux_b_right;
    surround = 32767.0f * volume_info.volume_aux_b_surround;

    if (voice->last_update.volume_aux_b == 0xFF || voice->volume_aux_b_left != left ||
        voice->volume_aux_b_right != right || voice->volume_aux_b_surround != surround) {
        voice->volume_aux_b_left = left;
        voice->volume_aux_b_right = right;
        voice->volume_aux_b_surround = surround;
        voice->changed[0] |= 4;
        voice->last_update.volume_aux_b = 0;
    }

    if ((voice->flags & 0x80000000) != 0) {
        u8 itd_pan = pan >> 16;

        voice->itd_shift_left = lbl_802DAA18[itd_pan];
        voice->itd_shift_right = 32 - lbl_802DAA18[itd_pan];
        voice->changed[0] |= 0x200;
    }
}
