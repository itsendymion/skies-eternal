typedef unsigned char u8;
typedef signed char s8;
typedef unsigned int u32;

typedef struct PlaybackInfo {
    u32 frequency;
    u8 stereo;
    u8 bits;
    s8 device_name[256];
    s8 version_text[256];
} PlaybackInfo;

typedef struct SynthInfo {
    u32 mix_frequency;
    u32 num_samples;
    PlaybackInfo playback;
    u8 voice_count;
    u8 maximum_music_voices;
    u8 maximum_effect_voices;
    u8 studio_count;
} SynthInfo;

extern SynthInfo lbl_8032B388;
extern volatile u32 lbl_80347DF8;
extern volatile u32 lbl_80347DFC;
extern volatile u32 lbl_80347E00;
extern void *lbl_80347E04;
extern u8 lbl_80347E08;
extern void (*lbl_80347E0C)(void);

extern void *memset(void *destination, int value, u32 length);
extern void DCFlushRange(void *address, u32 length);
extern void fn_802416A0(void (*callback)(void));
extern void fn_802416E4(u32 address, u32 length);
extern void *fn_802855BC(u32 length);
extern void fn_802850C4(void);

#define CACHED_TO_PHYSICAL(address) ((u32)(__UINTPTR_TYPE__)(address) - 0x80000000)

u32 fn_802851E0(void (*callback)(void), u32 unused, u32 *output_frequency)
{
    lbl_80347E04 = fn_802855BC(0xA00);
    if (lbl_80347E04 != 0) {
        memset(lbl_80347E04, 0, 0xA00);
        DCFlushRange(lbl_80347E04, 0xA00);
        lbl_80347E08 = 1;
        lbl_80347DFC = 0;
        lbl_80347E00 = 1;
        lbl_80347DF8 = 0;
        lbl_80347E0C = callback;
        fn_802416A0(fn_802850C4);
        fn_802416E4(CACHED_TO_PHYSICAL(lbl_80347E04) + (lbl_80347E08 * 0x280), 0x280);
        lbl_8032B388.num_samples = 0x20;
        *output_frequency = 32000;
        return 1;
    }

    return 0;
}
