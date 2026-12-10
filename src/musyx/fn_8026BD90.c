#include "musyx_synth_voice_full_types.h"

typedef struct MusyxMasterFader {
    float volume;
    float target;
    float start;
    float time;
    float deltaTime;
    float pauseVolume;
    float pauseTarget;
    float pauseStart;
    float pauseTime;
    float pauseDeltaTime;
    MusyxU32 sequenceId;
    MusyxU8 sequenceMode;
    MusyxU8 type;
} MusyxMasterFader;

extern MusyxSynthVoice *lbl_80347CB0;
extern MusyxU64 lbl_80347CC0;
extern MusyxMasterFader lbl_8032B59C[];
extern MusyxU8 lbl_8032BB9C[];
extern MusyxU32 lbl_80347CAC;

extern MusyxU32 fn_802836C8(MusyxU32 voiceIndex);
extern MusyxU16 fn_80282998(MusyxSynthVoice *voice);
extern MusyxU16 fn_80282B48(MusyxSynthVoice *voice);
extern MusyxU16 fn_80282878(MusyxSynthVoice *voice);
extern MusyxU16 fn_802828C0(MusyxSynthVoice *voice);
extern MusyxU16 fn_80282830(MusyxSynthVoice *voice);
extern MusyxU16 fn_80282A70(MusyxSynthVoice *voice);
extern MusyxU16 fn_80282A28(MusyxSynthVoice *voice);
extern MusyxU16 fn_80282B00(MusyxSynthVoice *voice);
extern MusyxU16 fn_80282AB8(MusyxSynthVoice *voice);
extern void fn_80283CB4(MusyxU32 voiceIndex, int volumeTable,
                        float volume, MusyxU32 pan, MusyxU32 surroundPan,
                        float auxiliaryA, float auxiliaryB);
extern void fn_802836F0(MusyxU32 voiceIndex, MusyxU32 priority);
extern MusyxU8 fn_802836C0(void);
extern void fn_8026C48C(MusyxSynthVoice *voice, MusyxS32 jobType,
                        MusyxU32 delay);

static inline void update_time_controller(MusyxSynthVoice *voice)
{
    if (voice->prefix.timeUsedByInput == 0) {
        return;
    }
    voice->prefix.timeUsedByInput = 0;
    voice->midiDirtyFlags = 0x1FFF;
}

static inline float multiply_fader(float pauseVolume, float volume)
{
    return pauseVolume * volume;
}

static inline float apply_effects_fader(float groupVolume,
                                        float effectsVolume)
{
    return groupVolume * effectsVolume;
}

void fn_8026BD90(MusyxU32 voiceIndex)
{
    MusyxSynthVoice *voice;
    MusyxMasterFader *effectsFader;
    MusyxU32 deltaTime;
    MusyxU16 modulation;
    float volume;
    float auxiliaryA;
    float auxiliaryB;
    float fader;
    float voiceVolume;
    MusyxU32 volumeUpdate;
    float lfo;
    float scale;
    float modulationScale;
    MusyxS32 pan;
    float preVolume;
    float postVolume;

    voice = &lbl_80347CB0[voiceIndex];
    if (fn_802836C8(voiceIndex) == 0 && voice->prefix.address == 0) {
        goto end;
    }

    deltaTime = lbl_80347CC0 - voice->prefix.lastZeroCallTime;
    voice->prefix.lastZeroCallTime = lbl_80347CC0;

    if ((voice->prefix.controlFlags & 0x8000) != 0) {
        voice->envelopeCurrent += voice->envelopeDelta * (deltaTime >> 8);
        if (voice->envelopeDelta < 0) {
            if ((MusyxS32)voice->envelopeTarget >=
                (MusyxS32)voice->envelopeCurrent) {
                voice->envelopeCurrent = voice->envelopeTarget;
                voice->prefix.controlFlags &= ~0x8000ULL;
            }
        } else if ((MusyxS32)voice->envelopeTarget <=
                   (MusyxS32)voice->envelopeCurrent) {
            voice->envelopeCurrent = voice->envelopeTarget;
            voice->prefix.controlFlags &= ~0x8000ULL;
        }
        voice->volume = voice->envelopeCurrent;
        volumeUpdate = 1;
    } else {
        volumeUpdate =
            (voice->prefix.controlFlags & 0x100000000000ULL) != 0;
    }

    voice->prefix.controlFlags &= ~0x100000000000ULL;

    effectsFader = &lbl_8032B59C[voice->prefix.effectsVoice ? 22 : 21];
    fader = apply_effects_fader(
        multiply_fader(
            lbl_8032B59C[voice->prefix.volumeGroup].pauseVolume,
            lbl_8032B59C[voice->prefix.volumeGroup].volume),
        effectsFader->volume);

    if (voice->prefix.track != 0xFF) {
        volume = fader * (float)lbl_8032BB9C[voice->prefix.track] *
                 (1.0f / 127.0f);
    } else {
        volume = fader;
    }

    if (volume != voice->lastVolumeFaderScale) {
        voice->lastVolumeFaderScale = volume;
        volumeUpdate = 1;
    }

    voiceVolume = (float)voice->volume * (1.0f / (8192.0f * 1016.0f));

    if ((voice->tremoloScale | voice->tremoloModulationAddScale) != 0) {
        modulation = fn_80282998(voice);
        lfo = (float)(8192 -
                      (8192 - ((MusyxS16)fn_80282B48(voice) - 8192) >> 1)) *
              (1.0f / 8192.0f);
        modulationScale =
            1.0f - (float)modulation *
                       (4096 - voice->tremoloModulationAddScale) *
                       1.490207e-08f;
        scale = (float)voice->tremoloScale * modulationScale *
                (1.0f / 4096.0f);
        if (voice->tremoloCurrentScale < scale) {
            if ((voice->tremoloCurrentScale += 0.2f) > scale) {
                voice->tremoloCurrentScale = scale;
            }
        } else if (voice->tremoloCurrentScale > scale) {
            if ((voice->tremoloCurrentScale -= 0.2f) < scale) {
                voice->tremoloCurrentScale = scale;
            }
        }
        voiceVolume *=
            1.0f - lfo * (1.0f - voice->tremoloCurrentScale);
        volumeUpdate = 1;
    }

    if ((lbl_80347CAC & 1) == 0) {
        if ((voice->prefix.controlFlags & 0x200000000000ULL) != 0 ||
            (voice->midiDirtyFlags & 6) != 0) {
            voice->prefix.controlFlags &= ~0x200000000000ULL;
            pan = voice->panning[0] + (fn_80282878(voice) - 8192) * 0x200;
            voice->lastPan = pan < 0 ? 0 : pan > 0x7F0000 ? 0x7F0000 : pan;

            if ((lbl_80347CAC & 2) != 0) {
                if ((voice->lastSurroundPan =
                         voice->panning[1] + fn_802828C0(voice) * 512) >
                    0x7F0000) {
                    voice->lastSurroundPan = 0x7F0000;
                }
            } else {
                voice->lastSurroundPan = 0;
            }
            volumeUpdate = 1;
        } else if ((lbl_80347CAC & 2) == 0) {
            voice->lastSurroundPan = 0;
        }
    } else {
        voice->lastPan = 0x400000;
        voice->lastSurroundPan = 0;
        volumeUpdate |=
            (voice->prefix.controlFlags & 0x200000000000ULL) != 0;
        voice->prefix.controlFlags &= ~0x200000000000ULL;
    }

    if (volumeUpdate || (voice->midiDirtyFlags & 0xF01) != 0) {
        preVolume = voiceVolume;
        postVolume = voiceVolume * volume * (float)fn_80282830(voice) *
                     (1.0f / 16383.0f);
        auxiliaryA =
            (float)voice->reverbVolumeOffset * (1.0f / 127.0f) +
            (preVolume * (float)fn_80282A28(voice) * (1.0f / 16383.0f) +
             (float)voice->reverbVolumeScale *
                 (postVolume * (float)fn_80282A70(voice) *
                  (1.0f / 16383.0f)) *
                 (1.0f / 127.0f));
        auxiliaryB =
            preVolume * (float)fn_80282AB8(voice) * (1.0f / 16383.0f) +
            postVolume * (float)fn_80282B00(voice) * (1.0f / 16383.0f);
        voice->currentOutputVolume = (MusyxU16)(postVolume * 32767.0f);
        fn_80283CB4(voiceIndex, voice->volumeTable, postVolume,
                    voice->lastPan, voice->lastSurroundPan,
                    auxiliaryA, auxiliaryB);
    }

    if (voice->prefix.age != 0) {
        if ((MusyxS32)(voice->prefix.age -=
                           voice->prefix.ageSpeed * deltaTime) < 0) {
            voice->prefix.age = 0;
        }
        fn_802836F0(voiceIndex,
                    voice->prefix.priority << 24 | voice->prefix.age >> 15);
    }

    fn_8026C48C(voice, 1, (5 - fn_802836C0()) * 256);

end:
    update_time_controller(voice);
}
