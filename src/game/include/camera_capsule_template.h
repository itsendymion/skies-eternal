/*
 * CameraCapsuleTemplate: the record at camera_capsule_template.
 * The capsule template the field camera's main collision volume is made from: offset (0, -20, 0), radius 5
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto camera_capsule_template itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_CAMERA_CAPSULE_TEMPLATE_H
#define SKIES_CAMERA_CAPSULE_TEMPLATE_H

#include "vec3f.h"

typedef struct CameraCapsuleTemplate {
    Vec3f position;
    float scale;
    float scale_10;
    float scale_14;
    float scale_18;
} CameraCapsuleTemplate;

_Static_assert(__builtin_offsetof(CameraCapsuleTemplate, position) == 0x0, "camera_capsule_template +0x0");
_Static_assert(__builtin_offsetof(CameraCapsuleTemplate, scale) == 0xC, "camera_capsule_template +0xC");
_Static_assert(__builtin_offsetof(CameraCapsuleTemplate, scale_10) == 0x10, "camera_capsule_template +0x10");
_Static_assert(__builtin_offsetof(CameraCapsuleTemplate, scale_14) == 0x14, "camera_capsule_template +0x14");
_Static_assert(__builtin_offsetof(CameraCapsuleTemplate, scale_18) == 0x18, "camera_capsule_template +0x18");

#endif
