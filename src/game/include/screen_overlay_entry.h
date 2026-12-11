/*
 * ScreenOverlayEntry: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SCREEN_OVERLAY_ENTRY_H
#define SKIES_SCREEN_OVERLAY_ENTRY_H

typedef struct ScreenOverlayEntry {
    unsigned int resource;
    float depth;
} ScreenOverlayEntry;

_Static_assert(__builtin_offsetof(ScreenOverlayEntry, resource) == 0x0, "ScreenOverlayEntry +0x0");
_Static_assert(__builtin_offsetof(ScreenOverlayEntry, depth) == 0x4, "ScreenOverlayEntry +0x4");

#endif
