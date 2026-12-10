typedef unsigned char MusyxU8;
typedef unsigned short MusyxU16;

extern MusyxU8 lbl_8033BC78[][16][134];
extern MusyxU8 lbl_8033FFF8[][134];

MusyxU16 fn_80281E38(int controller_wide,
                     int channel_wide,
                     int set_wide)
{ MusyxU8 controller = (MusyxU8)controller_wide; MusyxU8 channel = (MusyxU8)channel_wide; MusyxU8 set = (MusyxU8)set_wide; /* skies: narrowed on entry, as on PowerPC */
    if (channel != 0xFF) {
        if (set != 0xFF) {
            if (controller < 0x40) {
                return lbl_8033BC78[set][channel][controller & 0x1F] << 7 |
                       lbl_8033BC78[set][channel][(controller & 0x1F) + 0x20];
            }
            if (controller < 0x46) {
                return lbl_8033BC78[set][channel][controller] < 0x40
                           ? 0
                           : 0x3FFF;
            }
            if (controller >= 0x60 && controller < 0x66) {
                return 0;
            }
            if (controller == 0x80 || controller == 0x81) {
                return lbl_8033BC78[set][channel][controller & 0xFE] << 7 |
                       lbl_8033BC78[set][channel][(controller & 0xFE) + 1];
            }
            if (controller == 0x84 || controller == 0x85) {
                return lbl_8033BC78[set][channel][controller & 0xFE] << 7 |
                       lbl_8033BC78[set][channel][(controller & 0xFE) + 1];
            }
            return lbl_8033BC78[set][channel][controller] << 7;
        }

        if (controller < 0x40) {
            return lbl_8033FFF8[channel][controller & 0x1F] << 7 |
                   lbl_8033FFF8[channel][(controller & 0x1F) + 0x20];
        }
        if (controller < 0x46) {
            return lbl_8033FFF8[channel][controller] < 0x40 ? 0 : 0x3FFF;
        }
        if (controller >= 0x60 && controller < 0x66) {
            return 0;
        }
        if (controller == 0x80 || controller == 0x81) {
            return lbl_8033FFF8[channel][controller & 0xFE] << 7 |
                   lbl_8033FFF8[channel][(controller & 0xFE) + 1];
        }
        if (controller == 0x84 || controller == 0x85) {
            return lbl_8033FFF8[channel][controller & 0xFE] << 7 |
                   lbl_8033FFF8[channel][(controller & 0xFE) + 1];
        }
        return lbl_8033FFF8[channel][controller] << 7;
    }
    return 0;
}
