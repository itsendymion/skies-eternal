typedef unsigned char MusyxU8;
typedef unsigned short MusyxU16;

extern void fn_8028161C(int controller,
                        int channel,
                        int set,
                        int value);

void fn_80281C24(int controller_wide,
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
