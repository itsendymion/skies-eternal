typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct KeymapEntry {
    u16 id;
    s8 transpose;
    u8 panning;
    s16 priority_offset;
    u8 reserved[2];
} KeymapEntry;

extern KeymapEntry *fn_802739D0(int keymap_id);
extern u16 fn_80281E38(int control, int channel, int set);
extern u32 fn_8026A934(int key, int channel, int set, u32 new_voice_id,
                      u32 *rejected);
extern u32 fn_80278464(int macro_id, int priority, int max_voices,
                      u32 allocation_id, int key, int volume, int panning,
                      int channel, int set, int section, int step, int track_id,
                      int new_voice, int voice_group, int studio, u32 itd);
extern u32 fn_8026ABD4(int layer_id, int priority, int max_voices,
                      u32 allocation_id, int key, int volume, int panning,
                      int channel, int set, int section, int step, int track_id,
                      u32 voice_id_flags, int voice_group, int studio, u32 itd);

#define CLAMP(value, minimum, maximum) \
    ((value) > (maximum) ? (maximum) : \
     ((value) < (minimum) ? (minimum) : (value)))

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

u32 fn_8026AF94(int keymap_id_wide, int priority_wide, int max_voices_wide,
                u32 allocation_id, int key_wide, int volume_wide, int panning_wide,
                int channel_wide, int set_wide, int section_wide, int step_wide, int track_id_wide,
                u32 voice_id_flags, int voice_group_wide, int studio_wide, u32 itd)
{ u16 keymap_id = (u16)keymap_id_wide; s16 priority = (s16)priority_wide; u8 max_voices = (u8)max_voices_wide; u8 key = (u8)key_wide; u8 volume = (u8)volume_wide; u8 panning = (u8)panning_wide; u8 channel = (u8)channel_wide; u8 set = (u8)set_wide; u8 section = (u8)section_wide; u16 step = (u16)step_wide; u16 track_id = (u16)track_id_wide; u8 voice_group = (u8)voice_group_wide; u8 studio = (u8)studio_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 key_index;
    KeymapEntry *keymap;
    s32 adjusted_panning;
    s32 adjusted_key;
    u32 voice_id;

    if ((keymap = fn_802739D0(keymap_id)) != 0) {
        key_index = key & 0x7f;
        if (keymap[key_index].id != 0xffff &&
            (keymap[key_index].id & 0xc000) != 0x4000) {
            if ((keymap[key_index].panning & 0x80) == 0) {
                adjusted_panning = keymap[key].panning - 0x40;
                adjusted_panning += panning;
                if (adjusted_panning < 0) {
                    panning = 0;
                } else if (adjusted_panning > 0x7f) {
                    panning = 0x7f;
                } else {
                    panning = adjusted_panning;
                }
            } else {
                panning = 0x80;
            }

            adjusted_key = (key & 0x7f) + keymap[key_index].transpose;
            adjusted_key = CLAMP(adjusted_key, 0, 127);

            priority += keymap[key_index].priority_offset;
            priority = CLAMP(priority, 0, 0xff);

            if ((keymap[key_index].id & 0xc000) == 0) {
                if (!check_portamento(adjusted_key & 0xff, channel, set,
                                      voice_id_flags, &voice_id)) {
                    return 0xffffffff;
                }
                if (voice_id != 0xffffffff) {
                    return voice_id;
                }
                return fn_80278464(
                    keymap[key_index].id, priority, max_voices, allocation_id,
                    adjusted_key | key & 0x80, volume, panning, channel, set,
                    section, step, track_id, voice_id_flags, voice_group,
                    studio, itd);
            }

            return fn_8026ABD4(
                keymap[key_index].id, priority, max_voices, allocation_id,
                adjusted_key | key & 0x80, volume, panning, channel, set,
                section, step, track_id, voice_id_flags & 0xff, voice_group,
                studio, itd);
        }
    }

    return 0xffffffff;
}
