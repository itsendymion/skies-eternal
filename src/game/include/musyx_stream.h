/*
 * MusyX's stream table (streamInfo, lbl_8032C730) at its host layout, for the
 * overrides of the stream units that view it at retail offsets (fn_8026ED50,
 * fn_8026F20C, fn_8026F7D8, fn_802717C4).
 *
 * The table holds a callback and a buffer pointer, so on the host each entry is
 * 0x70 bytes, not retail's 0x64, and every member from the buffer on moves
 * (config/retail_data.json lays it out from this type). StreamInfo is the decomp's
 * own declaration (src/matching/fn_8026ECCC.c), which matches MusyX's STREAM_INFO
 * as the stream units compile it (MusyX 2.0.1) member for member.
 */

#ifndef SKIES_MUSYX_STREAM_H
#define SKIES_MUSYX_STREAM_H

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

_Static_assert(sizeof(StreamInfo) == 0x70, "host StreamInfo");
_Static_assert(__builtin_offsetof(StreamInfo, adpcm) == 0x2C, "host StreamInfo.adpcm");
_Static_assert(__builtin_offsetof(StreamInfo, voice) == 0x54, "host StreamInfo.voice");

extern StreamInfo lbl_8032C730[64];

#endif
