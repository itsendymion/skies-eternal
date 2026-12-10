typedef unsigned char u8;
typedef unsigned int u32;

extern u8 lbl_80342178[];
extern u8 lbl_8033FF78[];

static inline void store_byte_2(u8 *dst) {
    *dst = 2;
}

void fn_80282130(int arg0_wide, int arg1_wide) { u8 arg0 = (u8)arg0_wide; u8 arg1 = (u8)arg1_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 column = arg0;

    store_byte_2(arg1 != 0xff
                     ? lbl_8033FF78 + (arg1 << 4) + column
                     : lbl_80342178 + column);
}
