typedef unsigned char u8;

extern void fn_80284008(int value, void *record);

void fn_8026E294(int value_wide, void *record) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    fn_80284008(value, record);
}
