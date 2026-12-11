/*
 * WorldMarkerLabelState: the record at world_marker_label_state.
 * World-map place marker name-label state: mode (+0) 1 while the camera is in range of and facing a marker, else 2; direction (+8, byte) 1 or -1; +0xC the label's eased position
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto world_marker_label_state itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_WORLD_MARKER_LABEL_STATE_H
#define SKIES_WORLD_MARKER_LABEL_STATE_H

typedef struct WorldMarkerLabelState {
    signed char mode;
    unsigned char pad_01[0x7];
    signed char direction;
    unsigned char pad_09[0x3];
    float depth;
    float fade;
} WorldMarkerLabelState;

_Static_assert(__builtin_offsetof(WorldMarkerLabelState, mode) == 0x0, "world_marker_label_state +0x0");
_Static_assert(__builtin_offsetof(WorldMarkerLabelState, direction) == 0x8, "world_marker_label_state +0x8");
_Static_assert(__builtin_offsetof(WorldMarkerLabelState, depth) == 0xC, "world_marker_label_state +0xC");
_Static_assert(__builtin_offsetof(WorldMarkerLabelState, fade) == 0x10, "world_marker_label_state +0x10");

#endif
