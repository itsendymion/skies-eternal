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

static inline u32 adsr_get_index(AdsrVars* adsr) {
    s32 index = 193 - ((adsr->current_index + 0x8000) >> 16);
    return index < 0 ? 0 : index;
}

u32 fn_8027A5B4(AdsrVars* adsr) {
    u32 voice_done = 0;

    switch (adsr->mode) {
    case 0:
        switch (adsr->state) {
        case 0:
            if ((adsr->count = adsr->data.dls.attack_time)) {
                adsr->state = 1;
                adsr->current_volume = 0;
                adsr->current_delta = 0x7FFF0000 / adsr->data.dls.attack_time;
                goto done;
            }
        case 1:
            if ((adsr->count = adsr->data.dls.decay_time)) {
                adsr->state = 2;
                adsr->current_volume = 0x7FFF0000;
                adsr->current_delta =
                    -((0x7FFF0000 - adsr->data.dls.sustain_level * 0x10000) /
                      adsr->data.dls.decay_time);
                goto done;
            }
        case 2:
            if (adsr->data.dls.sustain_level != 0) {
                adsr->state = 3;
                adsr->current_volume = adsr->data.dls.sustain_level << 16;
                adsr->current_delta = 0;
                goto done;
            }
        case 4:
            break;
        default:
            goto done;
        }
        adsr->current_volume = 0;
        voice_done = 1;
        break;

    case 1:
        switch (adsr->state) {
        case 0:
            if ((adsr->count = adsr->data.dls.attack_time)) {
                adsr->state = 1;
                if (adsr->data.dls.attack_mode == 0) {
                    adsr->current_volume = 0;
                    adsr->current_delta = 0x7FFF0000 / adsr->count;
                } else {
                    adsr->current_volume = adsr->current_index = 0;
                    adsr->current_delta = 0x00C10000 / adsr->count;
                }
                goto done;
            }
        case 1:
            adsr->count =
                (adsr->data.dls.decay_time *
                 (((0xC1u - adsr->data.dls.sustain_level) * 0x10000) / 0xC1)) >>
                16;
            if (adsr->count) {
                adsr->state = 2;
                adsr->current_volume = 0x7FFF0000;
                adsr->current_index = 0x00C10000;
                adsr->current_delta =
                    -(((0xC1 - (u32)adsr->data.dls.sustain_level) * 0x10000) /
                      adsr->count);
                goto done;
            }
        case 2:
            if (adsr->data.dls.sustain_level) {
                adsr->state = 3;
                adsr->current_index = adsr->data.dls.sustain_level << 16;
                adsr->current_volume = lbl_802FD138[adsr_get_index(adsr)] << 16;
                adsr->current_delta = 0;
                goto done;
            }
            break;
        case 4:
            break;
        default:
            goto done;
        }
        adsr->current_volume = 0;
        voice_done = 1;
        break;
    }

done:
    return voice_done;
}
