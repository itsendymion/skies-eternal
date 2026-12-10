typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;

typedef struct SynthQueue {
    struct SynthQueue *next;
    struct SynthQueue *previous;
    u8 voice;
    u8 jobTableIndex;
} SynthQueue;

#pragma pack(push)
#pragma pack(4)
typedef struct SynthVoice {
    SynthQueue lowPrecisionJob;
    SynthQueue zeroOffsetJob;
    SynthQueue eventJob;
    u64 lastLowCallTime;
    u64 lastZeroCallTime;
} SynthVoice;
#pragma pack(pop)

extern u64 lbl_80347CC0;
extern void fn_8026C48C(SynthVoice *voice, u32 jobType, u32 deltaTime);

void fn_8026C5DC(SynthVoice *voice)
{
    voice->lastLowCallTime = lbl_80347CC0;
    voice->lastZeroCallTime = lbl_80347CC0;
    fn_8026C48C(voice, 0, 0);
    fn_8026C48C(voice, 1, 0);
}
