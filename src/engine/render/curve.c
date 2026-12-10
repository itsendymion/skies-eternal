/*
 * curve: curves and the small maths wrappers.
 *
 * Bezier and Catmull-Rom evaluation, and the library's scalar helpers over the C
 * maths routines: trig on the engine's angle unit, rounding, signed roots.
 *
 * The functions are in retail address order (0x80291458 to 0x80291A5C) and still carry
 * their address names.
 */

#include "msl_sqrtf.h"

typedef signed int s32;
typedef float f32;
typedef double f64;

typedef struct Vec3 {
    f32 x, y, z;
} Vec3;

typedef struct CurveShape {
    void *field_00;
    s32 *count;           /* the number of control points */
} CurveShape;

extern double __frsqrte(double value);
extern double fn_8026216C(double value);   /* ceil */
extern double fn_802622D8(double value);   /* cos */
extern double fn_802623AC(double value);   /* floor */
extern double fn_80262744(double value, double *integer_part);
extern double fn_80262840(double value);   /* sin */
extern f64 fn_802629F0(f64 base, f64 exponent);

s32 curve_binomial_coefficient(s32 n, s32 k);

/* --- 0x80291458: a Bezier curve of any degree at t --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void curve_bezier_any_degree(const Vec3 *points, Vec3 *out, CurveShape *curve, f32 t)
{
    s32 n;
    s32 i;
    s32 coefficient;
    f32 inverse;
    f32 a;
    f32 b;
    f32 weight;

    n = *curve->count - 1;
    inverse = 1.0f - t;
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    for (i = 0; i <= n; i++) {
        coefficient = curve_binomial_coefficient(n, i);
        a = fn_802629F0(t, (f32)i);
        b = fn_802629F0(inverse, (f32)(n - i));
        weight = b * ((f32)coefficient * a);
        out->x += weight * points[i].x;
        out->y += weight * points[i].y;
        out->z += weight * points[i].z;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802915C8: binomial coefficient --- */

/* Binomial coefficient C(n, k) as the product (n - k + 1)..n divided by
   k!, with both products accumulated in 32-bit signed integers. */
s32 curve_binomial_coefficient(s32 n, s32 k)
{
    s32 denominator;
    s32 numerator;

    denominator = 1;
    numerator = 1;
    while (k != 0) {
        numerator *= n - k + 1;
        denominator *= k;
        k--;
    }
    return numerator / denominator;
}

/* --- 0x802916B8: cosine of an angle in 65536ths of a turn --- */

f32 angle_cosine_16bit(s32 angle) {
    const f32 scaled_angle = 9.587378e-5f * (f32)angle;
    return (f32)fn_802622D8(scaled_angle);
}

/* --- 0x80291700: a cubic Bezier curve at t --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/* Evaluates a cubic Bezier curve at t. `points` holds the four control
   points as consecutive xyz triples; the Bernstein weights are
   u^3, 3tu^2, 3t^2u and t^3 with u = 1 - t. */
void curve_cubic_bezier(f32 t, const f32 *points, f32 *out)
{
    f32 u = 1.0f - t;
    f32 uuu = u * (u * u);
    f32 tuu = t * (3.0f * u * u);
    f32 ttu = t * (3.0f * u * t);
    f32 ttt = t * (t * t);

    out[0] = uuu * points[0] + tuu * points[3] + ttu * points[6] + ttt * points[9];
    out[1] = uuu * points[1] + tuu * points[4] + ttu * points[7] + ttt * points[10];
    out[2] = uuu * points[2] + tuu * points[5] + ttu * points[8] + ttt * points[11];
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802917A0: the fractional part --- */

float math_fractional_part(float value) {
    double integer_part;
    return fn_80262744(value, &integer_part);
}

/* --- 0x802917C8: a Catmull-Rom curve at t --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/* Catmull-Rom interpolation of four Vec3 control points at parameter t. */

void curve_catmull_rom(const Vec3 *points, Vec3 *out, Vec3 *unused, f32 t)
{
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 w0 = 0.5f * (-t3 + 2.0f * t2 - t);
    f32 w1 = 1.5f * t3 - 2.5f * t2 + 1.0f;
    f32 w2 = -1.5f * t3 + 2.0f * t2 + 0.5f * t;
    f32 w3 = 0.5f * (t3 - t2);

    out->x = w0 * points[0].x + w1 * points[1].x + w2 * points[2].x + w3 * points[3].x;
    out->y = w0 * points[0].y + w1 * points[1].y + w2 * points[2].y + w3 * points[3].y;
    out->z = w0 * points[0].z + w1 * points[1].z + w2 * points[2].z + w3 * points[3].z;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80291888: round toward zero --- */

float math_round_toward_zero(float value) {
    float out;

    if (value < 0.0f) {
        double abs_value = __fabs(value);
        float result = fn_802623AC((float)abs_value);

        out = -result;
    } else {
        double abs_value = __fabs(value);
        float result = fn_802623AC((float)abs_value);

        out = result;
    }

    return out;
}

/* --- 0x802918DC: round away from zero --- */

float math_round_away_from_zero(float value) {
    float out;

    if (value < 0.0f) {
        double abs_value = __fabs(value);
        float result = fn_8026216C((float)abs_value);

        out = -result;
    } else {
        double abs_value = __fabs(value);
        float result = fn_8026216C((float)abs_value);

        out = result;
    }

    return out;
}

/* --- 0x80291930: sine of an angle in 65536ths of a turn --- */

f32 angle_sine_16bit(s32 angle) {
    const f32 scaled_angle = 9.587378e-5f * (f32)angle;
    return (f32)fn_80262840(scaled_angle);
}

/* --- 0x80291978: reciprocal square root, keeping the sign --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
f32 math_signed_reciprocal_sqrt(double value) {
    f32 input;

    if (value < 0.0) {
        value = -value;
        input = value;
        if (input > 0.0f) {
            double estimate = __frsqrte(input);

            estimate = (0.5 * estimate) * (3.0 - (input * (estimate * estimate)));
            estimate = (0.5 * estimate) * (3.0 - (input * (estimate * estimate)));
            estimate = (0.5 * estimate) * (3.0 - (input * (estimate * estimate)));
            {
                volatile f32 output = input * estimate;
                input = output;
            }
        }
        input = -input;
    } else {
        input = value;
        if (input > 0.0f) {
            double estimate = __frsqrte(input);

            estimate = (0.5 * estimate) * (3.0 - (input * (estimate * estimate)));
            estimate = (0.5 * estimate) * (3.0 - (input * (estimate * estimate)));
            estimate = (0.5 * estimate) * (3.0 - (input * (estimate * estimate)));
            {
                volatile f32 output = input * estimate;
                input = output;
            }
        }
    }

    return 1.0f / input;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80291A5C: square root, keeping the sign --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
f32 math_signed_sqrt(double value)
{
    f32 result;
    if (value < 0.0) {
        result = -sqrtf((f32)-value);
    } else {
        result = sqrtf((f32)value);
    }
    return result;
}
#pragma STDC FP_CONTRACT OFF
