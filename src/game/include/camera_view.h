/*
 * CameraView: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_CAMERA_VIEW_H
#define SKIES_CAMERA_VIEW_H

#include "vec3f.h"

typedef struct CameraView {
    Vec3f position;
    union { Vec3f offset_0C; unsigned char offset_0C_xyz[12]; };
    union { unsigned short angle; short angle_s16; };
    short angle_1A;
    unsigned int mode;
} CameraView;

_Static_assert(__builtin_offsetof(CameraView, position) == 0x0, "CameraView +0x0");
_Static_assert(__builtin_offsetof(CameraView, offset_0C) == 0xC, "CameraView +0xC");
_Static_assert(__builtin_offsetof(CameraView, angle) == 0x18, "CameraView +0x18");
_Static_assert(__builtin_offsetof(CameraView, angle_1A) == 0x1A, "CameraView +0x1A");
_Static_assert(__builtin_offsetof(CameraView, mode) == 0x1C, "CameraView +0x1C");

#endif
