#ifndef SKIES_REBUILT_MSL_SQRTF_H
#define SKIES_REBUILT_MSL_SQRTF_H

/* CodeWarrior MSL_C math.h inline sqrtf, reproduced from the library header:
   a __frsqrte estimate refined by three Newton steps. The volatile result is
   the library's own source, not a matching device.
   Each including unit emits its own copies of the two double constants and of
   0.0f; alias them to the unit's retail sdata2 labels. */
extern double __frsqrte(double value);

static inline float sqrtf(float x)
{
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;

    if (x > 0.0f) {
        double guess = __frsqrte((double)x);

        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}

#endif
