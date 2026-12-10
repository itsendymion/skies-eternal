/*
 * Float-to-integer conversions as retail makes them, where C leaves the result open.
 *
 * CodeWarrior converts a float to a signed integer with `fctiwz`: toward zero,
 * saturating at 0x7FFFFFFF and 0x80000000, NaN giving 0x80000000; a narrower type
 * keeps the low bits of that word. To an unsigned 32-bit integer it calls
 * __cvt_fp2unsigned (fn_8025A1A4, src/host/os.c): negatives give 0, 2^32 and
 * above and NaN give 0xFFFFFFFF.
 *
 * In C both are undefined outside the type's range, and the hosts differ: arm64
 * saturates as the Gekko does (NaN gives 0), while x86-64 gives 0x80000000 for an
 * out-of-range signed conversion at either end and wraps a negative unsigned one
 * (0xFFFFFFFF for -1.0). Code that relies on retail's result converts through these,
 * so the Steam Deck plays as the Mac and the console do
 * (docs/lessons-learned.md, "x86-64 converts out-of-range floats differently";
 * tools/port/floatcast.py).
 */

#ifndef SKIES_FLOAT_CONVERT_H
#define SKIES_FLOAT_CONVERT_H

/* fctiwz: toward zero, saturating; NaN gives 0x80000000. */
static inline int ppc_fctiwz(double value)
{
    if (value != value) {
        return (int)0x80000000u;
    }
    if (value >= 2147483647.0) {
        return 0x7FFFFFFF;
    }
    if (value <= -2147483648.0) {
        return (int)0x80000000u;
    }
    return (int)value;
}

/* __cvt_fp2unsigned: negatives give 0; 2^32 and above, and NaN, give 0xFFFFFFFF. */
static inline unsigned int ppc_fp2unsigned(double value)
{
    if (value < 0.0) {
        return 0;
    }
    if (!(value < 4294967296.0)) {
        return 0xFFFFFFFFu;
    }
    return (unsigned int)value;
}

#endif
