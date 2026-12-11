/*
 * FieldScriptsFlags: a record of the game (named for what its views called it).
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 9: the views were grouped by following pointers between them). A member named for its offset
 * is not understood yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FIELD_SCRIPTS_FLAGS_H
#define SKIES_FIELD_SCRIPTS_FLAGS_H

typedef struct FieldScriptsFlags {
    unsigned char pad_00[0x84];
    unsigned int flags_84;
} FieldScriptsFlags;

_Static_assert(__builtin_offsetof(FieldScriptsFlags, flags_84) == 0x84, "FieldScriptsFlags +0x84");

#endif
