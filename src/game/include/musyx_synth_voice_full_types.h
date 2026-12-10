#ifndef MUSYX_SYNTH_VOICE_FULL_TYPES_H
#define MUSYX_SYNTH_VOICE_FULL_TYPES_H

#include "musyx_synth_voice_types.h"

typedef struct MusyxSynthLfoFull {
    MusyxU32 time;
    MusyxU32 period;
    MusyxS16 value;
    MusyxS16 lastValue;
} MusyxSynthLfoFull;

typedef struct MusyxAdsrStateFull {
    MusyxU8 mode;
    MusyxU8 state;
    MusyxU32 counter;
    MusyxS32 currentVolume;
    MusyxS32 currentIndex;
    MusyxS32 currentDelta;
    union {
        struct {
            MusyxU32 attackTime;
            MusyxU32 decayTime;
            MusyxU16 sustainLevel;
            MusyxU32 releaseTime;
            MusyxU16 cutoff;
            MusyxU8 attackMode;
        } dls;
        struct {
            MusyxU32 attackTime;
            MusyxU32 decayTime;
            MusyxU16 sustainLevel;
            MusyxU32 releaseTime;
        } linear;
    } data;
} MusyxAdsrStateFull;

typedef struct MusyxControlSourceFull {
    MusyxU8 midiController;
    MusyxU8 combine;
    MusyxS32 scale;
} MusyxControlSourceFull;

typedef struct MusyxControlDestinationFull {
    MusyxControlSourceFull sources[4];
    MusyxU16 oldValue;
    MusyxU8 sourceCount;
} MusyxControlDestinationFull;

#pragma pack(push)
#pragma pack(4)
typedef struct MusyxSynthVoice {
    MusyxSynthVoicePrefix prefix;
    MusyxU32 sampleInfo;
    MusyxU32 playbackFrequency;
    MusyxU16 currentNote;
    MusyxS8 currentDetune;
    MusyxU8 originalNote;
    MusyxU8 lastNote;
    MusyxU8 portamentoType;
    MusyxU16 portamentoLastControllerState;
    MusyxU32 portamentoDuration;
    MusyxU32 portamentoCurrentPitch;
    MusyxU32 portamentoTime;
    MusyxU8 vibratoKeyRange;
    MusyxU8 vibratoCentRange;
    MusyxU32 vibratoPeriod;
    MusyxU32 vibratoCurrentTime;
    MusyxS32 vibratoCurrentOffset;
    MusyxS16 vibratoModulationAddScale;
    MusyxU32 volume;
    MusyxU32 originalVolume;
    float lastVolumeFaderScale;
    MusyxU32 lastPan;
    MusyxU32 lastSurroundPan;
    float tremoloCurrentScale;
    MusyxU16 tremoloScale;
    MusyxU16 tremoloModulationAddScale;
    MusyxU32 panning[2];
    MusyxS32 panDelta[2];
    MusyxU32 panTarget[2];
    MusyxU32 panTime[2];
    MusyxU8 reverbVolumeScale;
    MusyxU8 reverbVolumeOffset;
    MusyxU8 volumeTable;
    MusyxU8 initialTimeDelayMode;
    MusyxS32 envelopeDelta;
    MusyxU32 envelopeTarget;
    MusyxU32 envelopeCurrent;
    MusyxU32 sweepOffset[2];
    MusyxS32 sweepAdd[2];
    MusyxS32 sweepCounter[2];
    MusyxU8 sweepNumber[2];
    MusyxSynthLfoFull lfo[2];
    MusyxU8 lfoUsedByInput[2];
    MusyxU8 pitchBendLowerKeyRange;
    MusyxU8 pitchBendUpperKeyRange;
    MusyxU16 pitchBendLast;
    MusyxAdsrStateFull pitchAdsr;
    MusyxS16 pitchAdsrRange;
    MusyxU16 currentPitch;
    struct {
        MusyxU8 volume;
        MusyxU8 pan;
        MusyxU8 midi;
        MusyxU8 midiSet;
        MusyxU8 section;
        MusyxU8 track;
        MusyxU8 volumeGroup;
        MusyxU8 studio;
        MusyxU8 initialTimeDelayMode;
    } setup;
    MusyxU32 midiDirtyFlags;
    MusyxControlDestinationFull inputVolume;
    MusyxControlDestinationFull inputPanning;
    MusyxControlDestinationFull inputSurroundPanning;
    MusyxControlDestinationFull inputPitchBend;
    MusyxControlDestinationFull inputDoppler;
    MusyxControlDestinationFull inputModulation;
    MusyxControlDestinationFull inputPedal;
    MusyxControlDestinationFull inputPortamento;
    MusyxControlDestinationFull inputPreAuxA;
    MusyxControlDestinationFull inputReverb;
    MusyxControlDestinationFull inputPreAuxB;
    MusyxControlDestinationFull inputPostAuxB;
    MusyxControlDestinationFull inputTremolo;
    MusyxU8 messageCount;
    MusyxU8 messageRead;
    MusyxU8 messageWrite;
    MusyxS32 messageQueue[4];
    MusyxU16 currentOutputVolume;
} MusyxSynthVoice;
#pragma pack(pop)

#endif
