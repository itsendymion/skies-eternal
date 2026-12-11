/*
 * CameraMarkerSphereTemplate: the record at camera_marker_sphere_template.
 * The sphere template the field camera's marker collision volume is made from
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto camera_marker_sphere_template itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_CAMERA_MARKER_SPHERE_TEMPLATE_H
#define SKIES_CAMERA_MARKER_SPHERE_TEMPLATE_H

#include "vec3f.h"

typedef struct CameraMarkerSphereTemplate {
    Vec3f a_00;
    float scale;
} CameraMarkerSphereTemplate;

_Static_assert(__builtin_offsetof(CameraMarkerSphereTemplate, a_00) == 0x0, "camera_marker_sphere_template +0x0");
_Static_assert(__builtin_offsetof(CameraMarkerSphereTemplate, scale) == 0xC, "camera_marker_sphere_template +0xC");

#endif
