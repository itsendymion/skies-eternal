typedef unsigned char u8;

extern u8 lbl_803421B8[][0x10];
extern u8 lbl_80342238[];

void fn_80282318(int index_wide, int group_wide, int value_wide) { u8 index = (u8)index_wide; u8 group = (u8)group_wide; u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (group != 0xFF) {
        lbl_803421B8[group][index] = value;
    } else {
        lbl_80342238[index] = value;
    }
}
