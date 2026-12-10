typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u32;
typedef float f32;

typedef struct PlaybackInfo {
    u32 frequency;
    u8 stereo;
    u8 bits;
    s8 device_name[256];
    s8 version_text[256];
} PlaybackInfo;

typedef struct SynthInfo {
    u32 mix_frequency;
    u32 sample_count;
    PlaybackInfo playback;
    u8 voice_count;
    u8 max_music;
    u8 max_effects;
    u8 studio_count;
} SynthInfo;

extern const f32 lbl_802FCD38[];
extern const f32 lbl_802FCF38[];
extern SynthInfo lbl_8032B388;

u32 fn_8027A478(int target_level_wide, u32 packed_value) { u8 target_level = (u8)target_level_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 source_level;
    f32 frequency;

    if (packed_value == (u32)-1) {
        packed_value = 0x40005622;
    }

    source_level = packed_value >> 24;

    if (target_level != source_level) {
        frequency = (f32)(packed_value & 0x00FFFFFF) *
                    (source_level < target_level
                         ? lbl_802FCD38[target_level - source_level]
                         : lbl_802FCF38[source_level - target_level]);
    } else {
        frequency = packed_value & 0x00FFFFFF;
    }

    return (4096.0f * frequency) / lbl_8032B388.mix_frequency;
}
