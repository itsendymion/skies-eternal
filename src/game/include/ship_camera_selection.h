/*
 * ShipCameraSelection: what ship_camera_selection points at.
 * The ship-battle camera selection block (0x6C retail bytes; two entries from +0x20)
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto ship_camera_selection itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SHIP_CAMERA_SELECTION_H
#define SKIES_SHIP_CAMERA_SELECTION_H

typedef struct ShipCameraSelection {
    unsigned char pad_00[0x18];
    int selected;
} ShipCameraSelection;

_Static_assert(__builtin_offsetof(ShipCameraSelection, selected) == 0x18, "ship_camera_selection +0x18");

#endif
