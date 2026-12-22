/* Compiled by clang (not VitaSDK's GCC) with the game code's flags, then linked by
 * VitaSDK's linker. Exercises newlib calls, doubles and floats across the hard-float
 * ABI, a struct with an enum (must be 4 bytes under -fno-short-enums), and 64-bit math. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

typedef enum { COLOR_RED, COLOR_GREEN } Color;
typedef struct { Color c; uint8_t tail; } WithEnum;

int clang_enum_size(void) { return (int)sizeof(Color); }
int clang_struct_size(void) { return (int)sizeof(WithEnum); }

double clang_mix(float a, double b, int64_t c) {
    volatile float f = a * 1.5f;
    return f + b * 2.0 + (double)(c / 3);
}

int clang_format(char *out, size_t size) {
    char tmp[64];
    float s = sqrtf(2.0f);
    memset(tmp, 0, sizeof tmp);
    snprintf(tmp, sizeof tmp, "sqrtf(2)=%.6f", (double)s);
    strncpy(out, tmp, size - 1);
    out[size - 1] = 0;
    return (int)strlen(out);
}
