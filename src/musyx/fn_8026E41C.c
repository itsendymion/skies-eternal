#include "musyx_synth_voice_full_types.h"

typedef signed short MusyxStreamS16;

typedef struct PlaybackInfo {
    MusyxU32 frequency;
    MusyxU8 stereo;
    MusyxU8 bits;
    MusyxS8 deviceName[256];
    MusyxS8 versionText[256];
} PlaybackInfo;

typedef struct SynthInfo {
    MusyxU32 mixFrequency;
    MusyxU32 sampleCount;
    PlaybackInfo playback;
    MusyxU8 voiceCount;
    MusyxU8 maximumMusicVoices;
    MusyxU8 maximumEffectVoices;
    MusyxU8 studioCount;
} SynthInfo;

typedef MusyxU32 (*StreamUpdateCallback)(void *firstBuffer,
                                         MusyxU32 firstLength,
                                         void *secondBuffer,
                                         MusyxU32 secondLength,
                                         MusyxU32 user);

typedef struct AdpcmStreamInfo {
    MusyxU16 coefficientCount;
    MusyxU8 initialPredictorScale;
    MusyxU8 loopPredictorScale;
    MusyxS16 loopHistory0;
    MusyxS16 loopHistory1;
    MusyxS16 coefficients[8][2];
} AdpcmStreamInfo;

typedef struct StreamInfo {
    MusyxU32 nextStreamHandle;
    MusyxU32 streamId;
    MusyxU32 flags;
    MusyxU8 state;
    MusyxU8 type;
    MusyxU8 hardwareStreamHandle;
    MusyxU8 lastPredictorScale;
    StreamUpdateCallback updateFunction;
    MusyxStreamS16 *buffer;
    MusyxU32 size;
    MusyxU32 bytes;
    MusyxU32 last;
    AdpcmStreamInfo adpcm;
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

typedef struct SampleInfo {
    MusyxU32 info;
    void *address;
    void *extraData;
    MusyxU32 offset;
    MusyxU32 length;
    MusyxU32 loop;
    MusyxU32 loopLength;
    MusyxU8 compressionType;
} SampleInfo;

extern SynthInfo lbl_8032B388;
extern StreamInfo lbl_8032C730[64];
extern MusyxSynthVoice *lbl_80347CB0;
extern MusyxU8 lbl_80347CCC;
extern MusyxU8 lbl_80347CCD;

extern void *fn_802841E4(MusyxU8 streamHandle);
extern void fn_80283B10(MusyxU32 voice, int predictorScale);
extern void fn_80283704(MusyxU32 voice,
                        int sourceVoice,
                        SampleInfo *sample,
                        MusyxU32 priority,
                        MusyxU32 age,
                        MusyxU32 voiceId,
                        MusyxU32 effectsVoice,
                        MusyxU32 start);
extern void fn_80283B88(MusyxU32 voice, MusyxU16 pitch);
extern void fn_80283CB4(MusyxU32 voice,
                        MusyxU32 mode,
                        float volume,
                        MusyxU32 pan,
                        MusyxU32 surroundPan,
                        float auxiliaryA,
                        float auxiliaryB);
extern void fn_80283B24(MusyxU32 voice, MusyxU8 studio);
extern void fn_80284114(void *buffer,
                        MusyxU32 offset,
                        MusyxU32 length,
                        int streamHandle,
                        void *callback,
                        MusyxU32 user);
extern MusyxU32 fn_80284070(MusyxU32 voice);

static inline void setHardwareMix(const StreamInfo *stream)
{
    fn_80283CB4(stream->voice, 0, 0.007874016f * stream->volume,
                stream->pan << 16,
                stream->surroundPan << 16,
                0.007874016f * stream->auxiliaryA,
                0.007874016f * stream->auxiliaryB);
}

void fn_8026E41C(void)
{
    MusyxU32 index;
    MusyxU32 currentPosition;
    MusyxU32 length;
    SampleInfo sample;
    StreamInfo *stream;
    float pitch;
    MusyxU32 voice;

    if (lbl_80347CCD != 0) {
        --lbl_80347CCD;
        return;
    }

    lbl_80347CCD = lbl_80347CCC;
    stream = &lbl_8032C730[0];
    for (index = 0; index < lbl_8032B388.voiceCount;
         ++index, ++stream) {
        switch (stream->state) {
        case 1:
            sample.info = stream->frequency | 0x40000000;
            sample.address =
                fn_802841E4(stream->hardwareStreamHandle);
            sample.offset = 0;
            sample.length = stream->size;
            sample.loop = 0;
            sample.loopLength = stream->size;

            switch (stream->type) {
            case 0:
                sample.compressionType = 2;
                break;
            case 1:
                sample.extraData = &stream->adpcm;
                sample.compressionType = 4;
                fn_80283B10(stream->voice,
                            stream->lastPredictorScale);
                stream->adpcm.loopPredictorScale =
                    stream->adpcm.initialPredictorScale =
                        stream->lastPredictorScale;
                break;
            }

            voice = stream->voice;
            fn_80283704(voice, -1, &sample, 1, -1,
                        lbl_80347CB0[voice].prefix.voiceId, 1, 1);
            pitch = stream->frequency /
                    (float)lbl_8032B388.mixFrequency;
            fn_80283B88(stream->voice,
                        pitch * 4096.0f);
            setHardwareMix(stream);
            fn_80283B24(stream->voice, stream->studio);
            stream->state = 2;
            if ((stream->flags & 0x20000) == 0) {
                fn_80284114(stream->buffer, 0, stream->bytes,
                            stream->hardwareStreamHandle, 0, 0);
            }
            break;

        case 2:
            currentPosition = fn_80284070(stream->voice);

            if (stream->type == 1) {
                currentPosition =
                    (currentPosition / 14) * 14;
            }

            if (stream->last != currentPosition) {
                if (stream->last < currentPosition) {
                    switch (stream->type) {
                    case 0:
                        length = stream->updateFunction(
                            stream->buffer + stream->last,
                            currentPosition - stream->last,
                            0, 0, stream->user);
                        if (length != 0 && stream->state == 2) {
                            currentPosition =
                                (stream->last + length) %
                                stream->size;
                            if ((stream->flags & 0x20000) == 0) {
                                if (currentPosition != 0) {
                                    fn_80284114(
                                        stream->buffer,
                                        stream->last * 2,
                                        (currentPosition -
                                         stream->last) * 2,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                } else {
                                    fn_80284114(
                                        stream->buffer,
                                        stream->last * 2,
                                        (stream->size -
                                         stream->last) * 2,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                }
                            }
                            stream->last = currentPosition;
                        }
                        break;

                    case 1: {
                        MusyxU32 offset =
                            (stream->last / 14) * 8;
                        length = stream->updateFunction(
                            (void *)((char *)stream->buffer /* skies: pointer sum */ +
                                     offset),
                            currentPosition - stream->last,
                            0, 0, stream->user);
                        if (length != 0 && stream->state == 2) {
                            currentPosition =
                                (stream->last + length) %
                                stream->size;
                            if ((stream->flags & 0x20000) == 0) {
                                if (currentPosition != 0) {
                                    fn_80284114(
                                        stream->buffer, offset,
                                        ((currentPosition + 13) /
                                         14) * 8 - offset,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                } else {
                                    fn_80284114(
                                        stream->buffer, offset,
                                        stream->bytes - offset,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                }
                            }
                            stream->last = currentPosition;
                        }
                        break;
                    }
                    }
                } else if (currentPosition == 0) {
                    switch (stream->type) {
                    case 0:
                        length = stream->updateFunction(
                            stream->buffer + stream->last,
                            stream->size - stream->last,
                            0, 0, stream->user);
                        if (length != 0 && stream->state == 2) {
                            currentPosition =
                                (stream->last + length) %
                                stream->size;
                            if ((stream->flags & 0x20000) == 0) {
                                if (currentPosition == 0) {
                                    fn_80284114(
                                        stream->buffer,
                                        stream->last * 2,
                                        stream->bytes -
                                        stream->last * 2,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                } else {
                                    fn_80284114(
                                        stream->buffer,
                                        stream->last * 2,
                                        (currentPosition -
                                         stream->last) * 2,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                }
                            }
                            stream->last = currentPosition;
                        }
                        break;

                    case 1: {
                        MusyxU32 offset =
                            (stream->last / 14) * 8;
                        length = stream->updateFunction(
                            (void *)((char *)stream->buffer /* skies: pointer sum */ +
                                     offset),
                            stream->size - stream->last,
                            0, 0, stream->user);
                        if (length != 0 && stream->state == 2) {
                            currentPosition =
                                (stream->last + length) %
                                stream->size;
                            if ((stream->flags & 0x20000) == 0) {
                                if (currentPosition == 0) {
                                    fn_80284114(
                                        stream->buffer, offset,
                                        stream->bytes - offset,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                } else {
                                    fn_80284114(
                                        stream->buffer, offset,
                                        ((currentPosition + 13) /
                                         14) * 8 - offset,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                }
                            }
                            stream->last = currentPosition;
                        }
                        break;
                    }
                    }
                } else {
                    switch (stream->type) {
                    case 0:
                        length = stream->updateFunction(
                            stream->buffer + stream->last,
                            stream->size - stream->last,
                            stream->buffer, currentPosition,
                            stream->user);
                        if (length != 0 && stream->state == 2) {
                            currentPosition =
                                (stream->last + length) %
                                stream->size;
                            if ((stream->flags & 0x20000) == 0) {
                                if (length >
                                    stream->size - stream->last) {
                                    fn_80284114(
                                        stream->buffer,
                                        stream->last * 2,
                                        stream->bytes -
                                        stream->last * 2,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                    fn_80284114(
                                        stream->buffer, 0,
                                        currentPosition * 2,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                } else if (currentPosition == 0) {
                                    fn_80284114(
                                        stream->buffer,
                                        stream->last * 2,
                                        stream->bytes -
                                        stream->last * 2,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                } else {
                                    fn_80284114(
                                        stream->buffer,
                                        stream->last * 2,
                                        (currentPosition -
                                         stream->last) * 2,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                }
                            }
                            stream->last = currentPosition;
                        }
                        break;

                    case 1: {
                        MusyxU32 offset =
                            (stream->last / 14) * 8;
                        length = stream->updateFunction(
                            (void *)((char *)stream->buffer /* skies: pointer sum */ +
                                     offset),
                            stream->size - stream->last,
                            stream->buffer, currentPosition,
                            stream->user);
                        if (length != 0 && stream->state == 2) {
                            currentPosition =
                                (stream->last + length) %
                                stream->size;
                            if ((stream->flags & 0x20000) == 0) {
                                if (length >
                                    stream->size - stream->last) {
                                    fn_80284114(
                                        stream->buffer, offset,
                                        stream->bytes - offset,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                    fn_80284114(
                                        stream->buffer, 0,
                                        (currentPosition / 14) << 3,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                } else if (currentPosition == 0) {
                                    fn_80284114(
                                        stream->buffer, offset,
                                        stream->bytes - offset,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                } else {
                                    fn_80284114(
                                        stream->buffer, offset,
                                        ((currentPosition + 13) /
                                         14) * 8 - offset,
                                        stream->hardwareStreamHandle,
                                        0, 0);
                                }
                            }
                            stream->last = currentPosition;
                        }
                        break;
                    }
                    }
                }

                if (stream->state == 2 &&
                    (stream->flags & 0x20000) == 0 &&
                    stream->type == 1) {
                    fn_80283B10(
                        stream->voice,
                        (stream->lastPredictorScale =
                             *(const unsigned char *)(stream->buffer) /* skies: first byte, read through the uncached mirror */));
                }
            }
            break;
        }
    }
}

#if defined(__vita__)
/*
 * The Vita runs the ticks on a thread of their own (scratch/vita-game/platform/sound_thread.c).
 * Whether none of the next `ticks` can make a stream's update function do anything: each stream
 * playing is asked (audio_stream.c) whether it has nothing to do before `reach` more samples.
 */
extern int vita_audio_stream_idle(MusyxU32 user, MusyxU32 reach);

int vita_streams_idle(int ticks)
{
    MusyxU32 index;

    for (index = 0; index < lbl_8032B388.voiceCount; ++index) {
        const StreamInfo *stream = &lbl_8032C730[index];
        MusyxU32 moved = 0;

        if (stream->state != 1 && stream->state != 2) {
            continue;
        }
        if (stream->state == 2) {
            const MusyxU32 position = fn_80284070(stream->voice);
            moved = position >= stream->last ? position - stream->last : stream->size - stream->last + position;
        }
        if (!vita_audio_stream_idle(stream->user, moved + ticks * (stream->frequency / 200 + 1) + 64)) {
            return 0;
        }
    }
    return 1;
}

/* Of ticks vita_streams_idle already answered for, with some of them perhaps running now: whether
 * the game's side of each stream (a read started, the stream stopped) has left that answer true. */
int vita_streams_still_idle(void)
{
    MusyxU32 index;

    for (index = 0; index < lbl_8032B388.voiceCount; ++index) {
        const StreamInfo *stream = &lbl_8032C730[index];

        if ((stream->state == 1 || stream->state == 2) && !vita_audio_stream_idle(stream->user, 0)) {
            return 0;
        }
    }
    return 1;
}
#endif
