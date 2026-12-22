/* Included before every runtime source of the Vita build. */
#pragma once
#define TIME_UTC 1
#ifdef __cplusplus
extern "C" {
#endif
struct timespec;
int timespec_get(struct timespec *now, int base);
#ifdef __cplusplus
}
#endif
