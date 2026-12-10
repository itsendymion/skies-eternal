typedef unsigned char u8;

extern void fn_80284FCC(int index);

void fn_802841C4(int index_wide) { u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    fn_80284FCC(index);
}
