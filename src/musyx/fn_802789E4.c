#include "musyx_synth_voice_types.h"

struct MusyxVidList {
    MusyxVidList *next;
    MusyxVidList *previous;
    MusyxU32 publicId;
    MusyxU32 rootVoiceId;
};

typedef struct MusyxSynthLfo {
    MusyxU32 time;
    MusyxU32 period;
    MusyxS16 value;
    MusyxS16 lastValue;
} MusyxSynthLfo;

typedef struct MusyxAdsrState {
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
} MusyxAdsrState;

typedef struct MusyxControlSource {
    MusyxU8 midiController;
    MusyxU8 combine;
    MusyxS32 scale;
} MusyxControlSource;

typedef struct MusyxControlDestination {
    MusyxControlSource sources[4];
    MusyxU16 oldValue;
    MusyxU8 sourceCount;
} MusyxControlDestination;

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
    MusyxSynthLfo lfo[2];
    MusyxU8 lfoUsedByInput[2];
    MusyxU8 pitchBendLowerKeyRange;
    MusyxU8 pitchBendUpperKeyRange;
    MusyxU16 pitchBendLast;
    MusyxAdsrState pitchAdsr;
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
    MusyxControlDestination inputVolume;
    MusyxControlDestination inputPanning;
    MusyxControlDestination inputSurroundPanning;
    MusyxControlDestination inputPitchBend;
    MusyxControlDestination inputDoppler;
    MusyxControlDestination inputModulation;
    MusyxControlDestination inputPedal;
    MusyxControlDestination inputPortamento;
    MusyxControlDestination inputPreAuxA;
    MusyxControlDestination inputReverb;
    MusyxControlDestination inputPreAuxB;
    MusyxControlDestination inputPostAuxB;
    MusyxControlDestination inputTremolo;
    MusyxU8 messageCount;
    MusyxU8 messageRead;
    MusyxU8 messageWrite;
    MusyxS32 messageQueue[4];
    MusyxU16 currentOutputVolume;
} MusyxSynthVoice;
#pragma pack(pop)

extern MusyxSynthVoice *lbl_80347CB0;
extern MusyxVidList *lbl_80347D38;
extern MusyxVidList *lbl_80347D3C;

void fn_8027A284(MusyxSynthVoicePrefix *voice);

static inline void remove_voice_id(MusyxVidList **voiceIdList)
{
    if ((*voiceIdList)->previous != 0) {
        (*voiceIdList)->previous->next = (*voiceIdList)->next;
    } else {
        lbl_80347D3C = (*voiceIdList)->next;
    }

    if ((*voiceIdList)->next != 0) {
        (*voiceIdList)->next->previous = (*voiceIdList)->previous;
    }

    (*voiceIdList)->next = lbl_80347D38;

    if (lbl_80347D38 != 0) {
        lbl_80347D38->previous = *voiceIdList;
    }

    (*voiceIdList)->previous = 0;
    lbl_80347D38 = *voiceIdList;
    *voiceIdList = 0;
}

void fn_802789E4(MusyxSynthVoice *voice)
{
    if (voice->prefix.voiceId == 0xFFFFFFFF) {
        return;
    }

    fn_8027A284(&voice->prefix);
    if (voice->prefix.parentVoiceId != 0xFFFFFFFF) {
        lbl_80347CB0[voice->prefix.parentVoiceId & 0xFF]
            .prefix.childVoiceId = voice->prefix.childVoiceId;
        if (voice->prefix.childVoiceId != 0xFFFFFFFF) {
            lbl_80347CB0[voice->prefix.childVoiceId & 0xFF]
                .prefix.parentVoiceId = voice->prefix.parentVoiceId;
        }

        remove_voice_id(&voice->prefix.voiceIdList);
    } else if (voice->prefix.childVoiceId != 0xFFFFFFFF) {
        voice->prefix.voiceIdList->rootVoiceId =
            voice->prefix.childVoiceId;
        lbl_80347CB0[voice->prefix.childVoiceId & 0xFF]
            .prefix.parentVoiceId = 0xFFFFFFFF;
        lbl_80347CB0[voice->prefix.childVoiceId & 0xFF]
            .prefix.voiceIdMasterList = voice->prefix.voiceIdMasterList;
        if (voice->prefix.voiceIdList != voice->prefix.voiceIdMasterList) {
            remove_voice_id(&voice->prefix.voiceIdList);
        }

        voice->prefix.voiceIdMasterList =
            voice->prefix.voiceIdList = 0;
    } else if (voice->prefix.voiceIdList !=
               voice->prefix.voiceIdMasterList) {
        remove_voice_id(&voice->prefix.voiceIdList);
        remove_voice_id(&voice->prefix.voiceIdMasterList);
    } else {
        remove_voice_id(&voice->prefix.voiceIdList);
        voice->prefix.voiceIdMasterList = 0;
    }
}
