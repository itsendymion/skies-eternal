typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct AdsrVars {
    u8 mode;
    u8 state;
    u32 count;
    s32 current_volume;
    s32 current_index;
    s32 current_delta;
    union {
        struct {
            u32 attack_time;
            u32 decay_time;
            u16 sustain_level;
            u32 release_time;
            u16 cutoff;
            u8 attack_mode;
        } dls;
        struct {
            u32 attack_time;
            u32 decay_time;
            u16 sustain_level;
            u32 release_time;
        } linear;
    } data;
} AdsrVars;

extern u16 lbl_802FD138[];
extern u32 fn_8027A5B4(AdsrVars* adsr);

static inline u32 adsr_get_index(AdsrVars* adsr) {
    s32 index = 193 - ((adsr->current_index + 0x8000) >> 16);
    return index < 0 ? 0 : index;
}

u32 fn_8027AB00(AdsrVars* adsr, u16* adsr_start, u16* adsr_delta) {
    s32 old_volume;
    u32 voice_done = 0;
    s32 volume_delta;

    switch (adsr->mode) {
    case 0:
        if (adsr->state != 3) {
            old_volume = adsr->current_volume;
            adsr->current_volume += adsr->current_delta;
            *adsr_start = old_volume >> 16;
            if (adsr->current_delta >= 0) {
                *adsr_delta = adsr->current_delta >> 21;
            } else {
                *adsr_delta = -(-adsr->current_delta >> 21);
            }

            if (--adsr->count == 0) {
                voice_done = fn_8027A5B4(adsr);
            }
        } else {
            *adsr_start = adsr->current_volume >> 16;
            *adsr_delta = 0;
        }
        break;

    case 1:
        if (adsr->state != 3) {
            old_volume = adsr->current_volume;
            if (adsr->data.dls.attack_mode == 0 && adsr->state == 1) {
                adsr->current_volume += adsr->current_delta;
            } else {
                adsr->current_index += adsr->current_delta;
                adsr->current_volume = lbl_802FD138[adsr_get_index(adsr)] << 16;
            }
            *adsr_start = old_volume >> 16;
            volume_delta = adsr->current_volume - old_volume;
            if (volume_delta >= 0) {
                *adsr_delta = volume_delta >> 21;
            } else {
                *adsr_delta = -(-volume_delta >> 21);
            }

            if (--adsr->count == 0) {
                voice_done = fn_8027A5B4(adsr);
            }
        } else {
            *adsr_start = adsr->current_volume >> 16;
            *adsr_delta = 0;
        }
        break;
    }

    return voice_done;
}
