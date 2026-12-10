typedef unsigned char u8;

extern void fn_8028403C(int value, void* object);

void fn_8026E2B4(int value_wide, void* object) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    fn_8028403C(value, object);
}
