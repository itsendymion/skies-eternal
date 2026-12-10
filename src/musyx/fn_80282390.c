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

typedef struct MusyxSynthVoiceInputView {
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
} MusyxSynthVoiceInputView;

extern MusyxS16 fn_802766FC(MusyxSynthVoiceInputView *voice,
                            MusyxU8 variableScope,
                            int variableIndex);
extern MusyxU16 fn_80281E38(int controller,
                            int channel,
                            int set);
extern MusyxU64 lbl_80347CC0;

#define MUSYX_MIN(a, b) ((a) > (b) ? (b) : (a))
#define MUSYX_CLAMP(value, minimum, maximum) \
    ((value) > (maximum) ? (maximum) : \
     (value) < (minimum) ? (minimum) : (value))
#define MUSYX_CLAMP_INV(value, minimum, maximum) \
    ((value) < (minimum) ? (minimum) : \
     (value) > (maximum) ? (maximum) : (value))

MusyxU16 fn_80282390(MusyxSynthVoiceInputView *voice,
                     MusyxControllerDestination *destination,
                     int channel_wide,
                     int set_wide)
{ MusyxU8 channel = (MusyxU8)channel_wide; MusyxU8 set = (MusyxU8)set_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU32 i;
    MusyxU32 value;
    MusyxU8 controller;
    MusyxS32 temporary;
    signed int combined;
    unsigned int isSigned;

    for (value = 0, i = 0; i < destination->sourceCount; ++i) {
        if (destination->source[i].combine & 0x10) {
            temporary = voice != 0
                            ? fn_802766FC(voice, 0,
                                         destination->source[i].midiController)
                            : 0;
            goto combine_signed_value;
        }

        controller = destination->source[i].midiController;
        if (controller == 128 || controller == 1 || controller == 10 ||
            controller == 160 || controller == 161 || controller == 131) {
            switch (controller) {
            case 160:
            case 161:
                if (voice != 0) {
                    temporary = voice->lfo[controller - 160].value << 1;
                    voice->lfoUsedByInput[controller - 160] = 1;
                } else {
                    temporary = 0;
                }
                break;
            default:
                temporary =
                    fn_80281E38(controller, channel, set) - 0x2000;
                break;
            }

combine_signed_value:
            temporary =
                (temporary * (destination->source[i].scale >> 1)) >> 15;
            temporary = MUSYX_CLAMP_INV(temporary, -0x2000, 0x1FFF);

            switch (destination->source[i].combine & 15) {
            case 0:
                value = temporary + 0x2000;
                isSigned = 1;
                break;
            case 1:
                if (isSigned != 0) {
                    combined = value + temporary;
                    combined -= 0x2000;
                    value =
                        MUSYX_CLAMP_INV(combined, -0x2000, 0x1FFF) +
                        0x2000;
                } else {
                    combined = value + temporary;
                    value = MUSYX_CLAMP(combined, 0, 0x3FFF);
                }
                break;
            case 2:
                if (isSigned != 0) {
                    combined =
                        (MusyxS32)((value - 0x2000) * temporary) >> 13;
                } else {
                    combined = (temporary * value) >> 13;
                    isSigned = 1;
                }
                value = MUSYX_CLAMP_INV(combined, -0x2000, 0x1FFF) +
                        0x2000;
                break;
            case 3:
                if (isSigned != 0) {
                    combined = (value - 0x2000) - temporary;
                    value =
                        MUSYX_CLAMP_INV(combined, -0x2000, 0x1FFF) +
                        0x2000;
                } else {
                    combined = value - temporary;
                    value = MUSYX_CLAMP(combined, 0, 0x3FFF);
                }
                break;
            }
        } else {
            switch (controller) {
            case 162:
                temporary = voice != 0 ? voice->originalNote << 7 : 0;
                break;
            case 163:
                temporary = voice != 0 ? voice->originalVolume >> 9 : 0;
                break;
            case 164:
                if (voice != 0) {
                    temporary =
                        (lbl_80347CC0 - voice->prefix.macroStartTime) >> 8;
                    if (temporary > 0x3FFF) {
                        temporary = 0x3FFF;
                    }
                    voice->prefix.timeUsedByInput = 1;
                } else {
                    temporary = 0;
                }
                break;
            default:
                temporary = fn_80281E38(controller, channel, set);
                break;
            }

            temporary =
                (temporary * (destination->source[i].scale >> 1)) >> 15;
            if (temporary > 0x3FFF) {
                temporary = 0x3FFF;
            }

            switch (destination->source[i].combine & 15) {
            case 0:
                value = temporary;
                isSigned = 0;
                break;
            case 1:
                if (isSigned != 0) {
                    combined = value + temporary;
                    combined -= 0x2000;
                    value =
                        MUSYX_CLAMP_INV(combined, -0x2000, 0x1FFF) +
                        0x2000;
                } else {
                    value += temporary;
                    value = MUSYX_MIN(value, 0x3FFF);
                }
                break;
            case 2:
                if (isSigned != 0) {
                    combined =
                        (MusyxS32)(temporary * (value - 0x2000)) >> 14;
                    value =
                        MUSYX_CLAMP_INV(combined, -0x2000, 0x1FFF) +
                        0x2000;
                } else {
                    value = (value * temporary) >> 14;
                    value = MUSYX_MIN(value, 0x3FFF);
                }
                break;
            case 3:
                if (isSigned != 0) {
                    combined = (value - 0x2000) - temporary;
                    value =
                        MUSYX_CLAMP_INV(combined, -0x2000, 0x1FFF) +
                        0x2000;
                } else {
                    combined = value - temporary;
                    value = MUSYX_CLAMP(combined, 0, 0x3FFF);
                }
                break;
            }
        }
    }

    destination->oldValue = value;
    return value;
}
