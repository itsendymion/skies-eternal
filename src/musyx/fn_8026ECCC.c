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
extern void fn_80279AA8(u32 voice);

void fn_8026ECCC(u32 voice)
{
    StreamInfo *stream = &lbl_8032C730[voice];

    switch (stream->state) {
    case 1:
    case 2:
        if (stream->state == 2) {
            fn_80279AA8(stream->voice);
        }
        stream->state = 3;
        stream->updateFunction(0, 0, 0, 0, stream->user);
        break;
    }
}
