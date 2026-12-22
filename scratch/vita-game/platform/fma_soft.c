/* fmaf for the real Vita's exact build (VITA_EXACT=soft, README "An exact build on the real Vita").
 *
 * The Mac, the GameCube and the emulator's exact build work out a * b + c in the sources that fuse it with
 * one rounding. The Vita's Cortex-A9 (VFPv3) has no instruction for that, so link.py turns the compiler's
 * contracted multiply-adds (llvm.fmuladd) into llvm.fma, which the code generator makes a call to this.
 *
 * The product of two floats is exact in a double. The sum is rounded to a double by round-to-odd (the
 * nearest double, moved to its odd neighbour toward the exact sum when it was inexact and even), and
 * that double rounded to a float: with 53 bits against 24, round-to-odd then round-to-nearest is the
 * exact sum rounded once (Boldo and Melquiond, "Emulation of FMA and correctly rounded sums: proved
 * algorithms using rounding to odd", 2008). The error of the sum is found exactly by TwoSum. A float's
 * product can neither overflow nor underflow a double, so only an infinite or NaN operand needs no care,
 * and those come out of the double sum as they would fused. Flush-to-zero is off in this build
 * (main_vita.c), so a result below the smallest normal float is rounded as the Mac's is. */
#include <stdint.h>
#include <string.h>

/* x * y + z rounded once. (A version that first tested the double's low bits for a halfway point, to skip
 * the rest, was slower on the Vita: moving a double to the core registers costs more than the sums.) */
static inline __attribute__((always_inline)) float one_rounding(float x, float y, float z) {
    const double p = (double)x * (double)y, c = (double)z;
    double s = p + c;
#ifdef FMA_DOUBLE
    return (float)s; /* rounded twice, wrong when the double sum lands on a float's halfway point (VITA_FMA=double) */
#else
    const double back = s - p, error = (p - (s - back)) + (c - back);
    uint64_t bits;
    if (error != 0.0 && s - s == 0.0) { /* inexact and finite */
        memcpy(&bits, &s, 8);
        if ((bits & 1) == 0) { /* to the odd neighbour on the exact sum's side */
            bits += (error > 0.0) == (s > 0.0) ? 1 : (uint64_t)-1;
            memcpy(&s, &bits, 8);
        }
    }
    return (float)s;
#endif
}

#ifdef FMA_INLINE
/* link.py turns each scalar llvm.fmuladd.f32 into a call to this, which link-time optimisation inlines. */
__attribute__((used, always_inline)) float vita_fmaf(float x, float y, float z) { return one_rounding(x, y, z); }
/* ... and each llvm.fmuladd.v4f32 (the vertex transforms') into this, a lane at a time. */
typedef float float4 __attribute__((ext_vector_type(4)));
__attribute__((used, always_inline)) float4 vita_fmaf4(float4 x, float4 y, float4 z) {
    float4 r;
    r.x = one_rounding(x.x, y.x, z.x);
    r.y = one_rounding(x.y, y.y, z.y);
    r.z = one_rounding(x.z, y.z, z.z);
    r.w = one_rounding(x.w, y.w, z.w);
    return r;
}
#else
/* For anything the code generator still calls fmaf for. */
__attribute__((used)) float fmaf(float x, float y, float z) { return one_rounding(x, y, z); }
#endif
