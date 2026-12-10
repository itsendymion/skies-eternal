#include "musyx_synth_voice_full_types.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct LayerEntry {
    u16 id;
    u8 key_low;
    u8 key_high;
    s8 transpose;
    u8 volume;
    s16 priority_offset;
    u8 panning;
    u8 reserved[3];
} LayerEntry;

extern MusyxSynthVoice *lbl_80347CB0;

extern LayerEntry *fn_80273A3C(int layer_id, u16 *count);
extern u16 fn_80281E38(int control, int channel, int set);
extern u32 fn_8026A934(int key, int channel, int set, u32 new_voice_id,
                      u32 *rejected);
extern u32 fn_80278D34(MusyxSynthVoice *voice);
extern u32 fn_80278464(int macro_id, int priority, int max_voices,
                      u32 allocation_id, int key, int volume, int panning,
                      int channel, int set, int section, int step, int track_id,
                      int new_voice, int voice_group, int studio, u32 itd);
extern u32 fn_8026AF94(int keymap_id, int priority, int max_voices,
                      u32 allocation_id, int key, int volume, int panning,
                      int channel, int set, int section, int step, int track_id,
                      u32 voice_id_flags, int voice_group, int studio, u32 itd);

#define CLAMP(value, minimum, maximum) \
    ((value) > (maximum) ? (maximum) : \
     ((value) < (minimum) ? (minimum) : (value)))
#define CLAMP_INVERSE(value, minimum, maximum) \
    ((value) < (minimum) ? (minimum) : \
     ((value) > (maximum) ? (maximum) : (value)))

static inline u32 check_portamento(int key_wide, int channel_wide, int set_wide,
                                   u32 new_voice_id, u32 *voice_id)
{ u8 key = (u8)key_wide; u8 channel = (u8)channel_wide; u8 set = (u8)set_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 rejected;

    if (fn_80281E38(65, channel, set) > 8064) {
        *voice_id = fn_8026A934(key & 0x7f, channel, set, new_voice_id,
                               &rejected);
        return !rejected;
    }
    *voice_id = 0xffffffff;
    return 1;
}

u32 fn_8026ABD4(int layer_id_wide, int priority_wide, int max_voices_wide,
                u32 allocation_id, int key_wide, int volume_wide, int panning_wide,
                int channel_wide, int set_wide, int section_wide, int step_wide, int track_id_wide,
                u32 voice_id_flags, int voice_group_wide, int studio_wide, u32 itd)
{ u16 layer_id = (u16)layer_id_wide; s16 priority = (s16)priority_wide; u8 max_voices = (u8)max_voices_wide; u8 key = (u8)key_wide; u8 volume = (u8)volume_wide; u8 panning = (u8)panning_wide; u8 channel = (u8)channel_wide; u8 set = (u8)set_wide; u8 section = (u8)section_wide; u16 step = (u16)step_wide; u16 track_id = (u16)track_id_wide; u8 voice_group = (u8)voice_group_wide; u8 studio = (u8)studio_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 count;
    u32 voice_id;
    u32 new_voice_id;
    u32 previous_voice_id;
    LayerEntry *layer;
    s32 adjusted_panning;
    s32 adjusted_key;
    u8 adjusted_volume;
    u8 key_index;

    voice_id = 0xffffffff;
    if ((layer = fn_80273A3C(layer_id, &count)) == 0) {
        goto end;
    }

    key_index = key & 0x7f;
    for (; count != 0; --count, ++layer) {
        if (layer->id == 0xffff || layer->key_low > key_index ||
            layer->key_high < key_index) {
            continue;
        }

        adjusted_key = key_index + layer->transpose;
        adjusted_key = CLAMP(adjusted_key, 0, 127);

        if ((layer->id & 0xc000) == 0) {
            if (check_portamento(adjusted_key, channel, set, 0,
                                 &new_voice_id)) {
                if (new_voice_id != 0xffffffff) {
                    goto apply_new_voice_id;
                } else {
                    goto start_new_voice_id;
                }
            }
            continue;
        }

    start_new_voice_id:
        if ((layer->panning & 0x80) == 0) {
            adjusted_panning = layer->panning - 0x40;
            adjusted_panning += panning;
            adjusted_panning = CLAMP_INVERSE(adjusted_panning, 0, 0x7f);
        } else {
            adjusted_panning = 0x80;
        }

        adjusted_volume = (volume * layer->volume) / 0x7f;
        priority += layer->priority_offset;
        priority = CLAMP(priority, 0, 0xff);

        switch (layer->id & 0xc000) {
        case 0:
            new_voice_id = fn_80278464(
                layer->id, priority, max_voices, allocation_id,
                adjusted_key | key & 0x80, adjusted_volume, adjusted_panning,
                channel, set, section, step, track_id, 0, voice_group, studio,
                itd);
            break;
        case 0x4000:
            new_voice_id = fn_8026AF94(
                layer->id, priority, max_voices, allocation_id,
                adjusted_key | key & 0x80, adjusted_volume, adjusted_panning,
                channel, set, section, step, track_id, 0, voice_group, studio,
                itd);
            break;
        case 0x8000:
            new_voice_id = fn_8026ABD4(
                layer->id, priority, max_voices, allocation_id,
                adjusted_key | key & 0x80, adjusted_volume, adjusted_panning,
                channel, set, section, step, track_id, 0, voice_group, studio,
                itd);
            break;
        }

        if (new_voice_id != 0xffffffff) {
        apply_new_voice_id:
            if (voice_id == 0xffffffff) {
                if (voice_id_flags != 0) {
                    voice_id = fn_80278D34(
                        &lbl_80347CB0[new_voice_id & 0xff]);
                } else {
                    voice_id = new_voice_id;
                }
            } else {
                lbl_80347CB0[previous_voice_id & 0xff].prefix.childVoiceId =
                    new_voice_id;
                lbl_80347CB0[new_voice_id & 0xff].prefix.parentVoiceId =
                    previous_voice_id;
            }
            previous_voice_id = new_voice_id;
            while (lbl_80347CB0[previous_voice_id & 0xff]
                       .prefix.childVoiceId !=
                   0xffffffff) {
                lbl_80347CB0[previous_voice_id & 0xff].prefix.blocked = 1;
                previous_voice_id =
                    lbl_80347CB0[previous_voice_id & 0xff]
                        .prefix.childVoiceId;
            }
            lbl_80347CB0[previous_voice_id & 0xff].prefix.blocked = 1;
        }
    }

end:
    return voice_id;
}
