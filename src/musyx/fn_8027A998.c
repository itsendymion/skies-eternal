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

extern u8 lbl_802FD2BC[];

static inline u32 adsr_start_release(AdsrVars* adsr, u32 release_time) {
    switch (adsr->mode) {
    case 0:
        adsr->state = 4;
        adsr->count = release_time;
        if (release_time == 0) {
            adsr->count = 1;
            adsr->current_delta = 0;
            return 1;
        }
        adsr->current_delta = -(adsr->current_volume / release_time);
        break;

    case 1:
        if (adsr->data.dls.attack_mode == 0 && adsr->state == 1) {
            adsr->current_index =
                (193 - lbl_802FD2BC[adsr->current_volume >> 21]) * 0x10000;
        }

        adsr->count =
            (u32)(3.238342E-4f * (float)adsr->current_index *
                  (float)release_time) >>
            12;
        adsr->state = 4;
        if (adsr->count == 0) {
            adsr->count = 1;
            adsr->current_delta = adsr->current_index = adsr->current_volume = 0;
            return 1;
        }

        adsr->current_delta = -(adsr->current_index / adsr->count);
        break;
    }

    return 0;
}

u32 fn_8027A998(AdsrVars* adsr) {
    switch (adsr->mode) {
    case 0:
    case 1:
        return adsr_start_release(adsr, adsr->data.dls.release_time);
    }

    return 0;
}
