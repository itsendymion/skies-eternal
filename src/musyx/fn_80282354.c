typedef unsigned char u8;

extern u8 lbl_803421B8[][0x10];
extern u8 lbl_80342238[];

u8 fn_80282354(int index_wide, int group_wide) { u8 index = (u8)index_wide; u8 group = (u8)group_wide; /* skies: narrowed on entry, as on PowerPC */
    if (group != 0xFF) {
        return lbl_803421B8[group][index];
    }
    return lbl_80342238[index];
}
