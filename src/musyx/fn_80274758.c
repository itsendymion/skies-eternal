#include "musyx_synth_voice_full_types.h"

extern MusyxU16 lbl_802FC8F0[13];

void fn_80274758(MusyxSynthVoice *voice)
{
    MusyxU32 frequencyRatio;
    MusyxU32 octaveRatio;
    MusyxU32 index;
    MusyxU32 frequency;
    MusyxU32 originalFrequency;
    MusyxU32 octave;
    MusyxS32 key;
    MusyxU8 originalKey;

    frequency = voice->playbackFrequency & 0xFFFFFF;
    originalFrequency = voice->sampleInfo & 0xFFFFFF;

    if (originalFrequency == frequency) {
        voice->currentNote = (MusyxU8)(voice->sampleInfo >> 24);
        voice->currentDetune = 0;
    } else if (originalFrequency < frequency) {
        frequencyRatio = (frequency << 12) / originalFrequency;
        octaveRatio = frequencyRatio >> 12;

        for (octave = 0; octave < 11; octave++) {
            if (octaveRatio < (1 << (octave + 1))) {
                break;
            }
        }

        frequencyRatio /= (1 << octave);

        for (index = 11;; index--) {
            if (frequencyRatio > lbl_802FC8F0[index]) {
                break;
            }
        }

        voice->currentNote =
            (voice->sampleInfo >> 24) + (octave * 12) + index;
        voice->currentDetune =
            ((frequencyRatio - lbl_802FC8F0[index]) * 100) /
            (lbl_802FC8F0[index + 1] - lbl_802FC8F0[index]);
    } else {
        frequencyRatio = (originalFrequency << 12) / frequency;
        octaveRatio = frequencyRatio >> 12;

        for (octave = 0; octave < 11; octave++) {
            if (octaveRatio < (1 << (octave + 1))) {
                break;
            }
        }

        frequencyRatio /= (1 << octave);

        for (index = 11;; index--) {
            if (frequencyRatio > lbl_802FC8F0[index]) {
                break;
            }
        }

        key = index + (octave * 12);
        originalKey = voice->sampleInfo >> 24;
        if (key > originalKey) {
            voice->currentNote = voice->currentDetune = 0;
        } else {
            voice->currentNote = originalKey - key;
            voice->currentDetune =
                ((lbl_802FC8F0[index] - frequencyRatio) * 100) /
                (lbl_802FC8F0[index + 1] - lbl_802FC8F0[index]);
        }
    }
}
