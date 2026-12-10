#include "trap.h"

#include <stdio.h>
#include <stdlib.h>

#ifdef __ANDROID__
#include <android/log.h>
#endif

void skies_trap(const char *name) {
    fprintf(stderr, "skies-eternal: the game called %s, which the port does not provide yet.\n"
                    "See docs/inventory/BOOT.md for the functions still stubbed.\n",
            name);
    fflush(stderr);
#ifdef __ANDROID__
    __android_log_print(ANDROID_LOG_FATAL, "skies-eternal", "the game called %s, which the port does not provide yet",
                        name);
#endif
    abort();
}
