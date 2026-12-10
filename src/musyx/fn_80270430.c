typedef signed int s32;
typedef signed short s16;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef u32 (*StreamCallback)(void *, u32, void *, u32, u32);

typedef struct AdpcmInfo {
    u16 coefficientCount;
    u8 initialPredictorScale;
    u8 loopPredictorScale;
    s16 loopHistory0;
    s16 loopHistory1;
    s16 coefficients[8][2];
} AdpcmInfo;

typedef struct StreamEntry {
    u32 next;
    u32 key;
    u32 flags;
    u8 state;
    u8 type;
    u8 hardwareStreamHandle;
    u8 lastPredictorScale;
    StreamCallback updateFunction;
    s16 *buffer;
    u32 size;
    u32 bytes;
    u32 last;
    AdpcmInfo adpcm;
    volatile u32 voice;
    u32 user;
    u32 frequency;
    u8 priority;
    u8 volume;
    u8 pan;
    u8 surroundPan;
    u8 auxiliaryA;
    u8 auxiliaryB;
    u8 originalPan;
    u8 originalSurroundPan;
    u8 studio;
} StreamEntry;

typedef struct SynthInfo {
    u32 mixFrequency;
    u8 unknown04[0x20];
} SynthInfo;

extern StreamEntry lbl_8032C730[64];
extern SynthInfo lbl_8032B388;
extern void fn_80285544(void);
extern void fn_8028550C(void);
extern void fn_80283B88(u32 voice, u16 pitch);
extern s32 fn_8026ED50(u32 key);

static inline u32 find_stream(u32 key) {
    u32 i;

    for (i = 0; i < 64; i++) {
        if (lbl_8032C730[i].state && key == lbl_8032C730[i].key) {
            return i;
        }
    }
    return -1;
}

#define SET_FREQUENCY(index) \
    lbl_8032C730[(index)].frequency = frequency; \
    if (lbl_8032C730[(index)].state == 2) { \
        pitch = (4096.0f * frequency) / lbl_8032B388.mixFrequency; \
        fn_80283B88(lbl_8032C730[(index)].voice, pitch); \
    }

void fn_80270430(u32 key, u32 frequency) {
    u32 i;
    u16 pitch;

    fn_80285544();
    if ((i = find_stream(key)) != -1) {
        SET_FREQUENCY(i);
        key = lbl_8032C730[i].next;
        if (key != -1) {
            u32 i;
            u16 pitch;

            fn_80285544();
            if ((i = find_stream(key)) != -1) {
                SET_FREQUENCY(i);
                key = lbl_8032C730[i].next;
                if (key != -1) {
                    u32 i;
                    u16 pitch;

                    fn_80285544();
                    if ((i = find_stream(key)) != -1) {
                        SET_FREQUENCY(i);
                        key = lbl_8032C730[i].next;
                        if (key != -1) {
                            u32 i;
                            u16 pitch;

                            fn_80285544();
                            i = fn_8026ED50(key);
                            if (i != -1) {
                                SET_FREQUENCY(i);
                                key = lbl_8032C730[i].next;
                                if (key != -1) {
                                    fn_80270430(key, frequency);
                                }
                            }
                            fn_8028550C();
                        }
                    }
                    fn_8028550C();
                }
            }
            fn_8028550C();
        }
    }
    fn_8028550C();
}
