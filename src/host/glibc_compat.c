/*
 * The Linux download is built against Ubuntu 22.04's C library (2.35) so that it runs on
 * any system at least as new (decision 0034, docs/steam-deck.md). aurora's prebuilt Dawn
 * (libwebgpu_dawn.a) was compiled against glibc 2.38 or newer, whose headers send
 * strtol and its kin to the C23 entry points __isoc23_strtol and the rest; 2.35 has none,
 * so the link fails. These forward them to the plain functions, which differ only in that
 * the C23 ones also read a "0b" prefix (base 0 or 2), which none of Dawn's callers parse.
 * Built only against a glibc older than 2.38; a newer one has its own.
 */

#if defined(__linux__) && !defined(__ANDROID__)
#include <stdlib.h>

#if defined(__GLIBC__) && (__GLIBC__ < 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ < 38))
long __isoc23_strtol(const char *text, char **end, int base) { return strtol(text, end, base); }
long long __isoc23_strtoll(const char *text, char **end, int base) { return strtoll(text, end, base); }
unsigned long __isoc23_strtoul(const char *text, char **end, int base) { return strtoul(text, end, base); }
unsigned long long __isoc23_strtoull(const char *text, char **end, int base) { return strtoull(text, end, base); }
#endif
#endif

/* ISO C wants a translation unit to declare something. */
typedef int skies_glibc_compat_unused;
