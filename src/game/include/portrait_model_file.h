/*
 * PortraitModelFile: what portrait_model_file points at.
 * The party portrait's model file (a pointer), loaded from the ARAM cache
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto portrait_model_file itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_PORTRAIT_MODEL_FILE_H
#define SKIES_PORTRAIT_MODEL_FILE_H

#include "guest.h"

typedef struct PortraitModelFile {
    unsigned char pad_00[0x4];
    GuestPtr resource;
} PortraitModelFile;

_Static_assert(__builtin_offsetof(PortraitModelFile, resource) == 0x4, "portrait_model_file +0x4");

#endif
