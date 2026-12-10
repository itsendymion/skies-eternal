/*
 * C library calls the game makes with GameCube-width sizes. The prelude renames them
 * (src/prelude/skies_prelude.h); these take the size as 32 bits, so the upper half of
 * the argument register never reaches the host function.
 */

#include <math.h>
#include <string.h>

typedef unsigned int u32;

void *skies_memcpy(void *dst, const void *src, u32 size) { return memcpy(dst, src, size); }
void *skies_memset(void *dst, int value, u32 size) { return memset(dst, value, size); }
void *skies_memmove(void *dst, const void *src, u32 size) { return memmove(dst, src, size); }
int skies_memcmp(const void *left, const void *right, u32 size) { return memcmp(left, right, size); }
char *skies_strncpy(char *dst, const char *src, u32 size) { return strncpy(dst, src, size); }
int skies_strncmp(const char *left, const char *right, u32 size) { return strncmp(left, right, size); }
char *skies_strncat(char *dst, const char *src, u32 size) { return strncat(dst, src, size); }

/* fmod (MSL's w_fmod). Only MusyX calls it (fn_8026980C, fn_80269CA8), and the
 * generated bridge covers what game and engine units call, so it is defined here. */
double fn_802629D0(double value, double divisor) { return fmod(value, divisor); }
