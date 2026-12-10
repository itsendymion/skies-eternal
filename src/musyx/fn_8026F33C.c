typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef unsigned int u32;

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

typedef struct StreamAdpcmParameters {
    s16 coefficients[8][2];
} StreamAdpcmParameters;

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

extern StreamInfo lbl_8032C730[64];
extern u32 lbl_80347CAC;
extern u32 lbl_80347CC8;

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern u32 fn_8026F794(u32 samples, u32 flags);
extern u8 fn_802841A4(u32 bytes);
extern u32 fn_8027116C(u32 streamId);

static inline u32 GeneratePublicId(void)
{
    u32 id;
    u32 index;

    do {
        if ((id = lbl_80347CC8++) == 0xFFFFFFFF) {
            id = lbl_80347CC8;
            ++lbl_80347CC8;
        }
        for (index = 0; index < 64; ++index) {
            if (lbl_8032C730[index].state != 0 && id == lbl_8032C730[index].streamId) {
                break;
            }
        }
    } while (index != 64);
    return id;
}

static inline void CheckOutputMode(u8 *pan, u8 *surroundPan)
{
    if (lbl_80347CAC & 1) {
        *pan = 64;
        *surroundPan = 0;
    } else if (!(lbl_80347CAC & 2)) {
        *surroundPan = 0;
    }
}

static inline void SetupVolumeAndPan(StreamInfo *stream, int volume_wide, int pan_wide, int surroundPan_wide,
                                     int auxiliaryA_wide, int auxiliaryB_wide)
{ u8 volume = (u8)volume_wide; u8 pan = (u8)pan_wide; u8 surroundPan = (u8)surroundPan_wide; u8 auxiliaryA = (u8)auxiliaryA_wide; u8 auxiliaryB = (u8)auxiliaryB_wide; /* skies: narrowed on entry, as on PowerPC */
    stream->originalPan = pan;
    stream->originalSurroundPan = surroundPan;
    CheckOutputMode(&pan, &surroundPan);
    stream->volume = volume;
    stream->pan = pan;
    stream->surroundPan = surroundPan;
    stream->auxiliaryA = auxiliaryA;
    stream->auxiliaryB = auxiliaryB;
}

u32 fn_8026F33C(int priority_wide, void *buffer, u32 samples, u32 frequency, int volume_wide, int pan_wide,
                int surroundPan_wide, int auxiliaryA_wide, int auxiliaryB_wide, int studio_wide, u32 flags,
                StreamUpdateCallback updateFunction, u32 user,
                StreamAdpcmParameters *adpcmParameters)
{ u8 priority = (u8)priority_wide; u8 volume = (u8)volume_wide; u8 pan = (u8)pan_wide; u8 surroundPan = (u8)surroundPan_wide; u8 auxiliaryA = (u8)auxiliaryA_wide; u8 auxiliaryB = (u8)auxiliaryB_wide; u8 studio = (u8)studio_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 streamId;
    u32 index;
    u32 bytes;
    u32 coefficient;

    fn_80285544();
    for (index = 0; index < 64; ++index) {
        if (lbl_8032C730[index].state == 0) {
            break;
        }
    }

    if (index != 64) {
        streamId = GeneratePublicId();
        lbl_8032C730[index].streamId = streamId;
        lbl_8032C730[index].flags = flags;
        bytes = fn_8026F794(samples, flags);
        lbl_8032C730[index].buffer = buffer;
        lbl_8032C730[index].size = samples;
        lbl_8032C730[index].bytes = bytes;
        lbl_8032C730[index].updateFunction = updateFunction;
        lbl_8032C730[index].voice = 0xFFFFFFFF;
        if (flags & 1) {
            if (adpcmParameters != 0) {
                for (coefficient = 0; coefficient < 8; ++coefficient) {
                    lbl_8032C730[index].adpcm.coefficients[coefficient][0] =
                        adpcmParameters->coefficients[coefficient][0];
                    lbl_8032C730[index].adpcm.coefficients[coefficient][1] =
                        adpcmParameters->coefficients[coefficient][1];
                }
                lbl_8032C730[index].adpcm.coefficientCount = 8;
            }
            lbl_8032C730[index].type = 1;
        } else {
            lbl_8032C730[index].type = 0;
        }

        lbl_8032C730[index].frequency = frequency;
        lbl_8032C730[index].studio = studio;
        lbl_8032C730[index].priority = priority;
        SetupVolumeAndPan(&lbl_8032C730[index], volume, pan, surroundPan, auxiliaryA,
                          auxiliaryB);
        lbl_8032C730[index].user = user;
        lbl_8032C730[index].nextStreamHandle = 0xFFFFFFFF;
        lbl_8032C730[index].state = 3;
        if ((lbl_8032C730[index].hardwareStreamHandle = fn_802841A4(bytes)) != 0xFF) {
            if (!(flags & 0x10000) && !fn_8027116C(streamId)) {
                streamId = 0xFFFFFFFF;
            }
        } else {
            streamId = 0xFFFFFFFF;
        }
        if (streamId == 0xFFFFFFFF) {
            lbl_8032C730[index].state = 0;
        }
    } else {
        streamId = 0xFFFFFFFF;
    }

    fn_8028550C();
    return streamId;
}
