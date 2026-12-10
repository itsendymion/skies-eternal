#include "musyx_synth_voice_full_types.h"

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

extern SynthInfo lbl_8032B388;
extern MusyxU32 lbl_80347CAC;
extern MusyxSynthVoice *lbl_80347CB0;

extern void fn_802843FC(void);
extern void fn_8026F20C(void);

typedef enum MusyxOutputMode {
    MUSYX_OUTPUT_MODE_MONO = 0,
    MUSYX_OUTPUT_MODE_STEREO = 1,
    MUSYX_OUTPUT_MODE_SURROUND = 2
} MusyxOutputMode;

void fn_8026DEB8(MusyxOutputMode outputMode)
{
    MusyxU32 index;
    MusyxU32 oldFlags;

    oldFlags = lbl_80347CAC;

    switch (outputMode) {
    case 0:
        lbl_80347CAC |= 1;
        lbl_80347CAC &= ~2;
        fn_802843FC();
        break;
    case 1:
        lbl_80347CAC &= ~1;
        lbl_80347CAC &= ~2;
        fn_802843FC();
        break;
    case MUSYX_OUTPUT_MODE_SURROUND:
        lbl_80347CAC &= ~1;
        lbl_80347CAC |= 2;
        fn_802843FC();
        break;
    default:
        break;
    }

    if (oldFlags == lbl_80347CAC) {
        return;
    }

    for (index = 0; index < lbl_8032B388.voiceCount; ++index) {
        lbl_80347CB0[index].prefix.controlFlags |=
            0x0000200000000000ULL;
    }
    fn_8026F20C();
}
