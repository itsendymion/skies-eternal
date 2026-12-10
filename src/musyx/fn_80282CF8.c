#include "musyx_synth_voice_types.h"

typedef struct MusyxControllerSource {
    MusyxU8 midiController;
    MusyxU8 combine;
    MusyxS32 scale;
} MusyxControllerSource;

typedef struct MusyxControllerDestination {
    MusyxControllerSource source[4];
    MusyxU16 oldValue;
    MusyxU8 sourceCount;
} MusyxControllerDestination;

typedef struct MusyxSynthLfo {
    MusyxU32 time;
    MusyxU32 period;
    MusyxS16 value;
    MusyxS16 lastValue;
} MusyxSynthLfo;

typedef struct MusyxAdsrVariables {
    MusyxU8 mode;
    MusyxU8 state;
    MusyxU32 count;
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
} MusyxAdsrVariables;

typedef struct MusyxVoiceSetup {
    MusyxU8 volume;
    MusyxU8 panning;
    MusyxU8 midiChannel;
    MusyxU8 midiSet;
    MusyxU8 section;
    MusyxU8 track;
    MusyxU8 volumeGroup;
    MusyxU8 studio;
    MusyxU8 initialTimeDelayMode;
} MusyxVoiceSetup;

typedef struct MusyxSynthVoiceControllerState {
    MusyxSynthVoicePrefix prefix;
    MusyxU32 soundInfo;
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
    MusyxS16 vibratoModulationScale;
    MusyxU32 volume;
    MusyxU32 originalVolume;
    float lastVolumeFaderScale;
    MusyxU32 lastPanning;
    MusyxU32 lastSurroundPanning;
    float tremoloCurrentScale;
    MusyxU16 tremoloScale;
    MusyxU16 tremoloModulationScale;
    MusyxU32 panning[2];
    MusyxS32 panningDelta[2];
    MusyxU32 panningTarget[2];
    MusyxU32 panningTime[2];
    MusyxU8 reverbVolumeScale;
    MusyxU8 reverbVolumeOffset;
    MusyxU8 volumeTable;
    MusyxU8 initialTimeDelayMode;
    MusyxS32 envelopeDelta;
    MusyxU32 envelopeTarget;
    MusyxU32 envelopeCurrent;
    MusyxU32 sweepOffset[2];
    MusyxS32 sweepAdd[2];
    MusyxS32 sweepCount[2];
    MusyxU8 sweepNumber[2];
    MusyxSynthLfo lfo[2];
    MusyxU8 lfoUsedByInput[2];
    MusyxU8 pitchBendLowerKeyRange;
    MusyxU8 pitchBendUpperKeyRange;
    MusyxU16 pitchBendLast;
    MusyxAdsrVariables pitchAdsr;
    MusyxS16 pitchAdsrRange;
    MusyxU16 currentPitch;
    MusyxVoiceSetup setup;
    MusyxU32 midiDirtyFlags;
    MusyxControllerDestination inputVolume;
    MusyxControllerDestination inputPanning;
    MusyxControllerDestination inputSurroundPanning;
    MusyxControllerDestination inputPitchBend;
    MusyxControllerDestination inputDoppler;
    MusyxControllerDestination inputModulation;
    MusyxControllerDestination inputPedal;
    MusyxControllerDestination inputPortamento;
    MusyxControllerDestination inputPreAuxA;
    MusyxControllerDestination inputReverb;
    MusyxControllerDestination inputPreAuxB;
    MusyxControllerDestination inputPostAuxB;
    MusyxControllerDestination inputTremolo;
} MusyxSynthVoiceControllerState;

extern MusyxControllerDestination lbl_8032BE2C[][4];
extern MusyxControllerDestination lbl_8032C2AC[][4];
extern MusyxU32 lbl_8033BA78[][16];

static inline void resetGlobalMidiDirtyFlags(void)
{
    MusyxU32 set;
    MusyxU32 channel;

    for (set = 0; set < 8; ++set) {
        for (channel = 0; channel < 16; ++channel) {
            lbl_8033BA78[set][channel] = 0xFF;
        }
    }
}

void fn_80282CF8(MusyxSynthVoiceControllerState *voice)
{
    MusyxU32 index;
    MusyxU32 studio;

    if (voice != 0) {
        voice->inputVolume.source[0].midiController = 7;
        voice->inputVolume.source[0].combine = 0;
        voice->inputVolume.source[0].scale = 0x10000;
        voice->inputVolume.source[1].midiController = 11;
        voice->inputVolume.source[1].combine = 2;
        voice->inputVolume.source[1].scale = 0x10000;
        voice->inputVolume.sourceCount = 2;

        voice->inputPanning.source[0].midiController = 10;
        voice->inputPanning.source[0].combine = 0;
        voice->inputPanning.source[0].scale = 0x10000;
        voice->inputPanning.sourceCount = 1;

        voice->inputSurroundPanning.source[0].midiController = 131;
        voice->inputSurroundPanning.source[0].combine = 0;
        voice->inputSurroundPanning.source[0].scale = 0x10000;
        voice->inputSurroundPanning.sourceCount = 1;

        voice->inputPitchBend.source[0].midiController = 128;
        voice->inputPitchBend.source[0].combine = 0;
        voice->inputPitchBend.source[0].scale = 0x10000;
        voice->inputPitchBend.sourceCount = 1;

        voice->inputModulation.source[0].midiController = 1;
        voice->inputModulation.source[0].combine = 0;
        voice->inputModulation.source[0].scale = 0x10000;
        voice->inputModulation.sourceCount = 1;

        voice->inputPedal.source[0].midiController = 64;
        voice->inputPedal.source[0].combine = 0;
        voice->inputPedal.source[0].scale = 0x10000;
        voice->inputPedal.sourceCount = 1;

        voice->inputPortamento.source[0].midiController = 65;
        voice->inputPortamento.source[0].combine = 0;
        voice->inputPortamento.source[0].scale = 0x10000;
        voice->inputPortamento.sourceCount = 1;

        voice->inputPreAuxA.sourceCount = 0;

        voice->inputReverb.source[0].midiController = 91;
        voice->inputReverb.source[0].combine = 0;
        voice->inputReverb.source[0].scale = 0x10000;
        voice->inputReverb.sourceCount = 1;

        voice->inputPreAuxB.sourceCount = 0;

        voice->inputPostAuxB.source[0].midiController = 93;
        voice->inputPostAuxB.source[0].combine = 0;
        voice->inputPostAuxB.source[0].scale = 0x10000;
        voice->inputPostAuxB.sourceCount = 1;

        voice->inputDoppler.source[0].midiController = 132;
        voice->inputDoppler.source[0].combine = 0;
        voice->inputDoppler.source[0].scale = 0x10000;
        voice->inputDoppler.sourceCount = 1;

        voice->inputTremolo.sourceCount = 0;
        voice->midiDirtyFlags = 0x1FFF;
        voice->lfoUsedByInput[0] = 0;
        voice->lfoUsedByInput[1] = 0;
        voice->prefix.timeUsedByInput = 0;
    } else {
        for (studio = 0; studio < 8; ++studio) {
            for (index = 0; index < 4; ++index) {
                lbl_8032C2AC[studio][index].sourceCount = 0;
                lbl_8032BE2C[studio][index].sourceCount = 0;
            }
        }

        resetGlobalMidiDirtyFlags();
    }
}
