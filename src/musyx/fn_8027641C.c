#include "musyx_synth_voice_full_types.h"

typedef struct MusyxControlSource {
    MusyxU8 midiController;
    MusyxU8 combine;
    MusyxS32 scale;
} MusyxControlSource;

typedef struct MusyxControlDestination {
    MusyxControlSource source[4];
    MusyxU16 oldValue;
    MusyxU8 sourceCount;
} MusyxControlDestination;

extern void fn_802815F8(MusyxU32 channel, MusyxU32 midiSet,
                        MusyxU32 dirtyMask);

extern void fn_8028216C(MusyxControlDestination *destination,
                        int controller, MusyxS32 scale,
                        int combine, MusyxU32 isVariable);

extern MusyxU64 lbl_802FCB40[4];
extern MusyxU32 lbl_802FCB60[4];
extern MusyxControlDestination lbl_8032BE2C[][4];

static inline void select_source(MusyxSynthVoice *voice,
                                 MusyxControlDestination *destination,
                                 MusyxStep *step, MusyxU64 testFlag,
                                 MusyxU32 dirtyFlag)
{
    MusyxU8 combine;
    MusyxS32 scale;

    if ((voice->prefix.controlFlags & testFlag) == 0) {
        combine = 0;
        voice->prefix.controlFlags |= testFlag;
    } else {
        combine = (MusyxU8)step->parameter[1];
    }

    scale = ((MusyxS16)(step->parameter[0] >> 16) << 16) / 100;
    if (scale < 0) {
        scale -= ((MusyxS8)(step->parameter[1] >> 16) << 8) / 100;
    } else {
        scale += ((MusyxS8)(step->parameter[1] >> 16) << 8) / 100;
    }

    fn_8028216C(destination, (MusyxU8)(step->parameter[0] >> 8),
                scale, combine,
                (MusyxU8)(step->parameter[1] >> 8) != 0);

    if ((dirtyFlag & 0x80000000) != 0) {
        fn_802815F8(voice->prefix.midiChannel,
                    voice->prefix.midiSet, dirtyFlag);
    } else {
        voice->midiDirtyFlags |= dirtyFlag;
    }
}

void fn_8027641C(MusyxSynthVoice *voice, MusyxStep *step)
{
    MusyxU32 index;

    index = (MusyxU8)(step->parameter[1] >> 24);
    select_source(voice, &lbl_8032BE2C[voice->prefix.studio][index],
                  step, lbl_802FCB40[index], lbl_802FCB60[index]);
}
