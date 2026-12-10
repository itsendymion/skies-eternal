#ifndef SKIES_REBUILT_FDLIBM_COMPAT_H
#define SKIES_REBUILT_FDLIBM_COMPAT_H

extern double __fabs(double value);
extern double __frsqrte(double value);
extern int float_nan[];
extern int fdlibm_huge_value[];

#define FDLIBM_HIGH_WORD(value) (*(int *)&(value))
#define FDLIBM_LOW_WORD(value) (*((unsigned *)&(value) + 1))
#define FDLIBM_NAN (*(float *)float_nan)
#define FDLIBM_HUGE (*(float *)fdlibm_huge_value)

static inline double fdlibm_fabs(double value)
{
    return __fabs(value);
}

static inline double fdlibm_sqrt(double value)
{
    if (value > 0.0) {
        double estimate = __frsqrte(value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        return value * estimate;
    } else if (value == 0) {
        return 0;
    } else if (value) {
        return FDLIBM_NAN;
    }

    return FDLIBM_HUGE;
}

#endif
