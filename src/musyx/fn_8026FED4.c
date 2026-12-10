typedef signed short MusyxS16;
typedef signed int MusyxS32;
typedef unsigned char MusyxU8;
typedef unsigned short MusyxU16;
typedef unsigned int MusyxU32;

typedef MusyxU32 (*StreamUpdateCallback)(void *firstBuffer,
                                         MusyxU32 firstLength,
                                         void *secondBuffer,
                                         MusyxU32 secondLength,
                                         MusyxU32 user);

typedef struct AdpcmInfo {
    MusyxU16 coefficientCount;
    MusyxU8 initialPredictorScale;
    MusyxU8 loopPredictorScale;
    MusyxS16 loopHistory0;
    MusyxS16 loopHistory1;
    MusyxS16 coefficients[8][2];
} AdpcmInfo;

typedef struct StreamInfo {
    MusyxU32 nextStreamHandle;
    MusyxU32 streamId;
    MusyxU32 flags;
    MusyxU8 state;
    MusyxU8 type;
    MusyxU8 hardwareStreamHandle;
    MusyxU8 lastPredictorScale;
    StreamUpdateCallback updateFunction;
    MusyxS16 *buffer;
    MusyxU32 size;
    MusyxU32 bytes;
    MusyxU32 last;
    AdpcmInfo adpcm;
    volatile MusyxU32 voice;
    MusyxU32 user;
    MusyxU32 frequency;
    MusyxU8 priority;
    MusyxU8 volume;
    MusyxU8 pan;
    MusyxU8 surroundPan;
    MusyxU8 auxiliaryA;
    MusyxU8 auxiliaryB;
    MusyxU8 originalPan;
    MusyxU8 originalSurroundPan;
    MusyxU8 studio;
} StreamInfo;

extern StreamInfo lbl_8032C730[64];
extern MusyxU32 lbl_80347CAC;

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern MusyxS32 fn_8026ED50(MusyxU32 streamId);
extern void fn_8026F194(MusyxU8 *pan, MusyxU8 *surroundPan);
extern void fn_80283CB4(MusyxU32 voice,
                        MusyxU32 mode,
                        MusyxU32 pan,
                        MusyxU32 surroundPan,
                        float volume,
                        float auxiliaryA,
                        float auxiliaryB);

static inline MusyxU32 find_local(MusyxU32 streamId)
{
    MusyxU32 index;

    for (index = 0; index < 64; ++index) {
        if (lbl_8032C730[index].state != 0 &&
            streamId == lbl_8032C730[index].streamId) {
            return index;
        }
    }
    return -1;
}

static inline void CheckOutputMode_local(MusyxU8 *pan,
                                         MusyxU8 *surroundPan)
{
    if (lbl_80347CAC & 1) {
        *pan = 64;
        *surroundPan = 0;
    } else if ((lbl_80347CAC & 2) == 0) {
        *surroundPan = 0;
    }
}

static inline void SetHWMix_local(const StreamInfo *stream)
{
    fn_80283CB4(stream->voice, 0, stream->pan << 16,
                stream->surroundPan << 16,
                0.007874016f * stream->volume,
                0.007874016f * stream->auxiliaryA,
                0.007874016f * stream->auxiliaryB);
}

static inline void SetupVolumeAndPan_local(StreamInfo *stream,
                                           int volume_wide,
                                           int pan_wide,
                                           int surroundPan_wide,
                                           int auxiliaryA_wide,
                                           int auxiliaryB_wide)
{ MusyxU8 volume = (MusyxU8)volume_wide; MusyxU8 pan = (MusyxU8)pan_wide; MusyxU8 surroundPan = (MusyxU8)surroundPan_wide; MusyxU8 auxiliaryA = (MusyxU8)auxiliaryA_wide; MusyxU8 auxiliaryB = (MusyxU8)auxiliaryB_wide; /* skies: narrowed on entry, as on PowerPC */
    stream->originalPan = pan;
    stream->originalSurroundPan = surroundPan;
    CheckOutputMode_local(&pan, &surroundPan);
    stream->volume = volume;
    stream->pan = pan;
    stream->surroundPan = surroundPan;
    stream->auxiliaryA = auxiliaryA;
    stream->auxiliaryB = auxiliaryB;
}

static inline void SetupVolumeAndPan_nested(StreamInfo *stream,
                                            int volume_wide,
                                            int pan_wide,
                                            int surroundPan_wide,
                                            int auxiliaryA_wide,
                                            int auxiliaryB_wide)
{ MusyxU8 volume = (MusyxU8)volume_wide; MusyxU8 pan = (MusyxU8)pan_wide; MusyxU8 surroundPan = (MusyxU8)surroundPan_wide; MusyxU8 auxiliaryA = (MusyxU8)auxiliaryA_wide; MusyxU8 auxiliaryB = (MusyxU8)auxiliaryB_wide; /* skies: narrowed on entry, as on PowerPC */
    stream->originalPan = pan;
    stream->originalSurroundPan = surroundPan;
    fn_8026F194(&pan, &surroundPan);
    stream->volume = volume;
    stream->pan = pan;
    stream->surroundPan = surroundPan;
    stream->auxiliaryA = auxiliaryA;
    stream->auxiliaryB = auxiliaryB;
}

extern void fn_8026F1C8(MusyxU8 *stream,
                        int volume,
                        int pan,
                        int surroundPan,
                        int auxiliaryA,
                        int auxiliaryB);
extern void fn_8026E390(const StreamInfo *stream);

extern void fn_8026FED4(MusyxU32 streamId,
                        int volume,
                        int pan,
                        int surroundPan,
                        int auxiliaryA,
                        int auxiliaryB);

void fn_8026FED4(MusyxU32 streamId,
                 int volume_wide,
                 int pan_wide,
                 int surroundPan_wide,
                 int auxiliaryA_wide,
                 int auxiliaryB_wide)
{ MusyxU8 volume = (MusyxU8)volume_wide; MusyxU8 pan = (MusyxU8)pan_wide; MusyxU8 surroundPan = (MusyxU8)surroundPan_wide; MusyxU8 auxiliaryA = (MusyxU8)auxiliaryA_wide; MusyxU8 auxiliaryB = (MusyxU8)auxiliaryB_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU32 index;

    fn_80285544();
    index = find_local(streamId);
    if (index != -1) {
        SetupVolumeAndPan_local(&lbl_8032C730[index], volume, pan,
                                surroundPan, auxiliaryA, auxiliaryB);
        if (lbl_8032C730[index].state == 2) {
            SetHWMix_local(&lbl_8032C730[index]);
        }
        if (lbl_8032C730[index].nextStreamHandle != -1) {
            streamId = lbl_8032C730[index].nextStreamHandle;

            fn_80285544();
            index = find_local(streamId);
            if (index != -1) {
                StreamInfo *nestedStream = &lbl_8032C730[index];

                SetupVolumeAndPan_nested(nestedStream, volume, pan,
                                         surroundPan, auxiliaryA,
                                         auxiliaryB);
                if (lbl_8032C730[index].state == 2) {
                    fn_80283CB4(nestedStream->voice, 0,
                                nestedStream->pan << 16,
                                nestedStream->surroundPan << 16,
                                0.007874016f * nestedStream->volume,
                                0.007874016f * nestedStream->auxiliaryA,
                                0.007874016f * nestedStream->auxiliaryB);
                }
                if (lbl_8032C730[index].nextStreamHandle != -1) {
                    MusyxU32 deepIndex;

                    streamId = lbl_8032C730[index].nextStreamHandle;

                    fn_80285544();
                    deepIndex = fn_8026ED50(streamId);
                    if (deepIndex != -1) {
                        fn_8026F1C8((MusyxU8 *)&lbl_8032C730[deepIndex], volume,
                                    pan, surroundPan, auxiliaryA, auxiliaryB);
                        if (lbl_8032C730[deepIndex].state == 2) {
                            fn_8026E390(&lbl_8032C730[deepIndex]);
                        }
                        if (lbl_8032C730[deepIndex].nextStreamHandle != -1) {
                            fn_8026FED4(lbl_8032C730[deepIndex].nextStreamHandle,
                                        volume, pan, surroundPan,
                                        auxiliaryA, auxiliaryB);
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
