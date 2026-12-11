#include "musyx_synth_voice_full_types.h"

extern MusyxSynthVoice *lbl_80347CB0;
extern MusyxU64 lbl_80347CC0;

extern MusyxU32 fn_802836C8(MusyxU32 voiceIndex);
extern MusyxS16 fn_802832E8(int angle);
extern MusyxU32 fn_8027AC98(MusyxAdsrStateFull *adsr,
                            MusyxU16 *start, MusyxU16 *delta);
extern MusyxU16 fn_80282908(MusyxSynthVoice *voice);
extern MusyxU16 fn_80282998(MusyxSynthVoice *voice);
extern MusyxU16 fn_80281E38(int controller, int midi,
                            int midiSet);
extern MusyxU32 fn_8027A478(int note, MusyxU32 sampleInfo);
extern MusyxS32 fn_8027A43C(int pitch);
extern MusyxU16 fn_80282950(MusyxSynthVoice *voice);
extern void fn_80283B88(MusyxU32 voiceIndex, MusyxU16 pitch);
extern void fn_8026C48C(MusyxSynthVoice *voice, MusyxS32 jobType,
                        MusyxU32 delay);

static inline MusyxU32 apply_portamento(MusyxSynthVoice *voice,
                                        MusyxU32 cents,
                                        MusyxU32 deltaTime)
{
    MusyxU32 oldPitch;

    if ((voice->prefix.controlFlags & 0x400) != 0 &&
        (MusyxS32)((voice->portamentoDuration - voice->portamentoTime) >> 8) > 0) {
        oldPitch = voice->portamentoCurrentPitch;
        voice->portamentoCurrentPitch +=
            (MusyxS32)deltaTime *
            ((MusyxS32)(cents - voice->portamentoCurrentPitch) >> 8) /
            (MusyxS32)((voice->portamentoDuration - voice->portamentoTime) >> 8);

        if ((oldPitch < cents && voice->portamentoCurrentPitch < cents) ||
            (oldPitch > cents && voice->portamentoCurrentPitch > cents)) {
            cents = voice->portamentoCurrentPitch;
            voice->portamentoTime += deltaTime;
        } else {
            voice->portamentoTime = voice->portamentoDuration;
        }
    }
    return cents;
}

static inline void initialize_portamento(MusyxSynthVoice *voice)
{
    if ((voice->prefix.controlFlags & 0x20000) != 0) {
        return;
    }

    if (voice->portamentoType == 1) {
        if ((voice->prefix.controlFlags & 0x1000) == 0) {
            voice->portamentoTime = 0;
        } else {
            voice->portamentoTime = voice->portamentoDuration;
        }
    } else {
        voice->portamentoTime = voice->portamentoDuration;
    }
    voice->portamentoCurrentPitch = voice->lastNote << 16;
}

static inline MusyxU32 convert_cents(MusyxSynthVoice *voice,
                                     MusyxU32 cents)
{
    MusyxU32 detune;
    MusyxU32 pitch;

    pitch = fn_8027A478(cents / 65536, voice->sampleInfo) * 65536;
    if ((detune = cents & 0xFFFF) != 0) {
        pitch += detune *
                 ((fn_8027A43C(pitch / 65536) & 0xFFFF) -
                  (pitch / 65536 & 0xFFFF));
    }
    return pitch;
}

static inline void update_time_controller(MusyxSynthVoice *voice)
{
    if (voice->prefix.timeUsedByInput == 0) {
        return;
    }

    voice->prefix.timeUsedByInput = 0;
    voice->midiDirtyFlags = 0x1FFF;
}

void fn_8026B64C(MusyxU32 voiceIndex)
{
    MusyxU32 index;
    MusyxS32 pitchBend;
    MusyxU32 cents;
    MusyxU32 pitch;
    MusyxU16 modulation;
    MusyxU16 portamento;
    MusyxU32 deltaTime;
    MusyxSynthVoice *voice;
    MusyxU32 counterDelta;
    MusyxU32 addFactor;
    MusyxU16 adsrStart;
    MusyxU16 adsrDelta;
    MusyxS32 vibratoRange;
    MusyxS32 vibratoOffset;

    voice = &lbl_80347CB0[voiceIndex];
    if (fn_802836C8(voiceIndex) == 0 && voice->prefix.address == 0) {
        goto end;
    }

    deltaTime = lbl_80347CC0 - voice->prefix.lastLowCallTime;
    voice->prefix.lastLowCallTime = lbl_80347CC0;
    for (index = 0; index < 2; ++index) {
        if (voice->lfo[index].period == 0) {
            continue;
        }
        voice->lfo[index].time += deltaTime;
        voice->lfo[index].value =
            fn_802832E8((MusyxU16)((voice->lfo[index].time % voice->lfo[index].period * 16) /
                        (voice->lfo[index].period / 256)));
        if (voice->lfo[index].value != voice->lfo[index].lastValue) {
            voice->lfo[index].lastValue = voice->lfo[index].value;
            if (voice->lfoUsedByInput[index]) {
                voice->lfoUsedByInput[index] = 0;
                voice->midiDirtyFlags |= 0x1FFF;
            }
        }
    }

    if ((voice->prefix.controlFlags & 0x2000) != 0) {
        voice->vibratoCurrentTime += deltaTime;
        voice->vibratoCurrentOffset =
            fn_802832E8((MusyxU16)((voice->vibratoCurrentTime % voice->vibratoPeriod * 16) /
                        (voice->vibratoPeriod / 256)));
    }

    if (voice->sweepNumber[0] | voice->sweepNumber[1]) {
        counterDelta = (deltaTime & 0x00FFFFFF) << 4;
        addFactor = deltaTime & 0x0FFFFFFF;
        for (index = 0; index < 2; ++index) {
            if (voice->sweepNumber[index] == 0) {
                continue;
            }
            voice->sweepCounter[index] -= counterDelta;
            if (voice->sweepCounter[index] <= 0) {
                voice->sweepCounter[index] = voice->sweepNumber[index] << 16;
                voice->sweepOffset[index] = 0;
            } else {
                voice->sweepOffset[index] +=
                    (voice->sweepAdd[index] >> 12) * addFactor;
            }
        }
    }

    for (index = 0; index < 2; ++index) {
        if (voice->panning[index] == voice->panTarget[index]) {
            continue;
        }
        voice->panTime[index] -= deltaTime;
        if ((MusyxS32)voice->panTime[index] <= 0) {
            voice->panning[index] = voice->panTarget[index];
            voice->panTime[index] = 0;
        } else {
            voice->panning[index] =
                voice->panTarget[index] -
                (voice->panTime[index] / 256) * voice->panDelta[index];
            voice->panning[index] =
                (MusyxS32)voice->panning[index] < 0
                    ? 0
                    : voice->panning[index] > 0x7F0000
                          ? 0x7F0000
                          : voice->panning[index];
        }
        voice->prefix.controlFlags |= 0x200000000000ULL;
    }

    if ((voice->prefix.controlFlags & 0x20000000000ULL) != 0 &&
        fn_8027AC98(&voice->pitchAdsr, &adsrStart, &adsrDelta)) {
        voice->prefix.controlFlags &= ~0x20000000000ULL;
    }

    cents = voice->currentNote * 65536 +
            (voice->currentDetune * 65536) / 100;
    if ((voice->prefix.controlFlags & 0x10030) != 0) {
        if (voice->prefix.midiChannel != 0xFF) {
            pitchBend = fn_80282908(voice);
            voice->pitchBendLast = pitchBend;
            goto adjust_pitch_bend;
        }
    } else {
        pitchBend = voice->pitchBendLast;
adjust_pitch_bend:
        if (pitchBend != 0x2000) {
            if ((pitchBend -= 0x2000) < 0) {
                cents += voice->pitchBendLowerKeyRange * pitchBend * 8;
            } else {
                cents += voice->pitchBendUpperKeyRange * pitchBend * 8;
            }
        }
    }

    if ((voice->prefix.controlFlags & 0x2000) != 0) {
        modulation = fn_80282998(voice);
        vibratoRange = voice->vibratoKeyRange * 256 +
                       (voice->vibratoCentRange * 256) / 100;
        if (voice->vibratoModulationAddScale != 0) {
            vibratoRange +=
                (voice->vibratoModulationAddScale *
                 ((modulation & 0x1FFFF) >> 7)) >> 7;
        }
        if ((voice->prefix.controlFlags & 0x4000) != 0) {
            vibratoOffset =
                (voice->vibratoCurrentOffset *
                 ((modulation & 0x1FFFF) >> 7)) >> 7;
        } else {
            vibratoOffset = voice->vibratoCurrentOffset;
        }
        cents += (vibratoRange * vibratoOffset) >> 4;
    }

    if (voice->prefix.midiChannel != 0xFF) {
        portamento = fn_80281E38(65, voice->prefix.midiChannel,
                                 voice->prefix.midiSet);
        if (portamento != voice->portamentoLastControllerState ||
            (voice->prefix.controlFlags & 0x21000) == 0x20000) {
            if (portamento <= 0x1F80) {
                voice->prefix.controlFlags &= ~0x400ULL;
            } else {
                if ((voice->prefix.controlFlags & 0x400) == 0) {
                    initialize_portamento(voice);
                }
                voice->prefix.controlFlags |= 0x400;
            }
            voice->prefix.controlFlags |= 0x1000;
            voice->portamentoLastControllerState = portamento;
        }
    }

    cents = apply_portamento(voice, cents, deltaTime);
    if ((voice->prefix.controlFlags & 0x20000000000ULL) != 0) {
        cents += voice->pitchAdsrRange *
                 (voice->pitchAdsr.currentVolume >> 16) >> 7;
    }

    pitch = convert_cents(voice, cents);
    pitch += voice->sweepOffset[0] + voice->sweepOffset[1];
    pitch = ((pitch >> 16) * fn_80282950(voice)) >> 13;
    voice->currentPitch = pitch;

    fn_80283B88(voiceIndex, pitch);
    fn_8026C48C(voice, 0, 0xF00);

end:
    update_time_controller(voice);
}
