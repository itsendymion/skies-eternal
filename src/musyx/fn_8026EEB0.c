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
extern void fn_80285544(void);
extern void fn_8028550C(void);
extern void fn_80284114(void *base, u32 offset, u32 bytes, int streamHandle,
                        void (*callback)(u32), u32 user);
extern void fn_80283B10(u32 voice, int predictorScale);

static inline u32 GetPrivateIndex(u32 publicId)
{
    u32 index;

    for (index = 0; index < 64; ++index) {
        if (lbl_8032C730[index].state != 0 && publicId == lbl_8032C730[index].streamId) {
            return index;
        }
    }
    return 0xFFFFFFFF;
}

void fn_8026EEB0(u32 streamId, u32 firstOffset, u32 firstLength, u32 secondOffset,
                 u32 secondLength)
{
    u32 index;

    fn_80285544();
    index = GetPrivateIndex(streamId);
    if (index != 0xFFFFFFFF) {
        switch (lbl_8032C730[index].type) {
        case 0:
            firstOffset <<= 1;
            firstLength <<= 1;
            secondOffset <<= 1;
            secondLength <<= 1;
            break;
        case 1:
            firstOffset = (firstOffset / 14) * 8;
            firstLength = ((firstLength + 13) / 14) * 8;
            secondOffset = (secondOffset / 14) * 8;
            secondLength = ((secondLength + 13) / 14) * 8;
            break;
        }

        if (firstLength != 0) {
            fn_80284114(lbl_8032C730[index].buffer, firstOffset, firstLength,
                        lbl_8032C730[index].hardwareStreamHandle, 0, 0);
        }
        if (secondLength != 0) {
            fn_80284114(lbl_8032C730[index].buffer, secondOffset, secondLength,
                        lbl_8032C730[index].hardwareStreamHandle, 0, 0);
        }

        if (lbl_8032C730[index].type == 1) {
            lbl_8032C730[index].lastPredictorScale =
                *(const unsigned char *)(lbl_8032C730[index].buffer) /* skies: first byte, read through the uncached mirror */;
            if (lbl_8032C730[index].voice != 0xFFFFFFFF) {
                fn_80283B10(lbl_8032C730[index].voice,
                            lbl_8032C730[index].lastPredictorScale);
            }
        }
    }
    fn_8028550C();
}
