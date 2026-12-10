#include "musyx_synth_voice_types.h"

extern void fn_8028161C(int controller,
                        int channel,
                        int set,
                        int value);

static inline void set_midi_controller_14(
    int controller_wide,
    int channel_wide,
    int set_wide,
    int value_wide)
{ MusyxU8 controller = (MusyxU8)controller_wide; MusyxU8 channel = (MusyxU8)channel_wide; MusyxU8 set = (MusyxU8)set_wide; MusyxU16 value = (MusyxU16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (channel == 0xFF) {
        return;
    }

    if (controller < 0x40) {
        fn_8028161C(controller & 0x1F,
                    channel, set, value >> 7);
        fn_8028161C((controller & 0x1F) + 0x20,
                    channel, set, value & 0x7F);
    } else if (controller == 0x80 ||
               controller == 0x81) {
        fn_8028161C(controller & 0xFE,
                    channel, set, value >> 7);
        fn_8028161C((controller & 0xFE) + 1,
                    channel, set, value & 0x7F);
    } else if (controller == 0x84 ||
               controller == 0x85) {
        fn_8028161C(controller & 0xFE,
                    channel, set, value >> 7);
        fn_8028161C((controller & 0xFE) + 1,
                    channel, set, value & 0x7F);
    } else {
        fn_8028161C(controller,
                    channel, set, value >> 7);
    }
}

static inline MusyxU8 translate_controller(
    int controller_wide)
{ MusyxU8 controller = (MusyxU8)controller_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (controller) {
    case 0x80:
        controller = 0x80;
        break;
    case 0x81:
        controller = 0x82;
        break;
    case 0x82:
        controller = 0xA0;
        break;
    case 0x83:
        controller = 0xA1;
        break;
    case 0x84:
        controller = 0x83;
        break;
    case 0x85:
        controller = 0x84;
        break;
    case 0x86:
        controller = 0xA2;
        break;
    case 0x87:
        controller = 0xA3;
        break;
    case 0x88:
        controller = 0xA4;
        break;
    }
    return controller;
}

void fn_802830E8(MusyxSynthVoicePrefix *voice,
                 int controller_wide,
                 int value_wide)
{ MusyxU8 controller = (MusyxU8)controller_wide; MusyxS16 value = (MusyxS16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    value = value < 0 ? 0
                      : value > 0x3FFF ? 0x3FFF
                                       : value;

    switch (translate_controller(controller)) {
    case 0xA1:
    case 0xA0:
        break;
    default:
        if (voice->midiChannel != 0xFF) {
            set_midi_controller_14(controller,
                                   voice->midiChannel,
                                   voice->midiSet,
                                   value);
        }
        break;
    }
}
