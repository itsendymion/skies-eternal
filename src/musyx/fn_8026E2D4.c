typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct PlaybackInfo {
    u32 frequency;
    u8 stereo;
    u8 bits;
    s8 deviceName[256];
    s8 versionText[256];
} PlaybackInfo;

typedef struct SynthInfo {
    u32 mixFrequency;
    u32 sampleCount;
    PlaybackInfo playback;
    u8 voiceCount;
    u8 maximumMusicVoices;
    u8 maximumEffectVoices;
    u8 studioCount;
} SynthInfo;

typedef u32 (*StreamUpdateCallback)(void *firstBuffer, u32 firstLength, void *secondBuffer,
                                    u32 secondLength, u32 user);

typedef struct AdpcmInfo {
    u16 coefficientCount;
    u8 initialPredictorScale;
    u8 loopPredictorScale;
    s16 loopHistory0;
    s16 loopHistory1;
    s16 coefficients[8][2];
} AdpcmInfo;

typedef struct StreamInfo {
    u32 nextStreamHandle;
    u32 streamId;
    u32 flags;
    u8 state;
    u8 type;
    u8 hardwareStreamHandle;
    u8 lastPredictorScale;
    StreamUpdateCallback updateFunction;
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
} StreamInfo;

extern SynthInfo lbl_8032B388;
extern StreamInfo lbl_8032C730[64];
extern u32 lbl_80347CC8;
extern u8 lbl_80347CCC;
extern u8 lbl_80347CCD;

void fn_8026E2D4(void)
{
    s32 index;

    lbl_80347CCD = 0;
    lbl_80347CCC = 3;
    for (index = 0; index < lbl_8032B388.voiceCount; ++index) {
        lbl_8032C730[index].state = 0;
    }
    lbl_80347CC8 = 0;
}
