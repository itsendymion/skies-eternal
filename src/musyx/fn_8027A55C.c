typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef double f64;

f64 fn_802629F0(f64 base, f64 exponent);

u32 fn_8027A55C(s32 value) {
    return (u32)(1000.0f *
                 (f32)fn_802629F0(2.0, 1.2715658e-8f * value));
}
