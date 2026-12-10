#include "musyx_synth_voice_types.h"

extern MusyxU8 lbl_8033FFF8[][134];

void fn_80282204(int controller_wide,
                 MusyxSynthVoicePrefix *destinationVoice,
                 MusyxSynthVoicePrefix *sourceVoice)
{ MusyxU8 controller = (MusyxU8)controller_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU8 destinationIndex;
    MusyxU8 sourceIndex;

    destinationIndex = destinationVoice->voiceId;
    sourceIndex = sourceVoice->voiceId;

    if (controller < 64) {
        lbl_8033FFF8[destinationIndex][controller & 31] =
            lbl_8033FFF8[sourceIndex][controller & 31];
        lbl_8033FFF8[destinationIndex][(controller & 31) + 32] =
            lbl_8033FFF8[sourceIndex][(controller & 31) + 32];
    } else if (controller == 128 || controller == 129) {
        lbl_8033FFF8[destinationIndex][controller & 254] =
            lbl_8033FFF8[sourceIndex][controller & 254];
        lbl_8033FFF8[destinationIndex][(controller & 254) + 1] =
            lbl_8033FFF8[sourceIndex][(controller & 254) + 1];
    } else if (controller == 132 || controller == 133) {
        lbl_8033FFF8[destinationIndex][controller & 254] =
            lbl_8033FFF8[sourceIndex][controller & 254];
        lbl_8033FFF8[destinationIndex][(controller & 254) + 1] =
            lbl_8033FFF8[sourceIndex][(controller & 254) + 1];
    } else {
        lbl_8033FFF8[destinationIndex][controller] =
            lbl_8033FFF8[sourceIndex][controller];
    }
}
