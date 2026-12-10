typedef signed int s32;
typedef unsigned short u16;
typedef float f32;

s32 fn_8027A43C(int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    return (s32)(1.0594631f * value);
}
