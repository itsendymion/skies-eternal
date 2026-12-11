/*
 * SoundTrackLoading: what sound_track_loading points at.
 * The track being loaded
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto sound_track_loading itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_SOUND_TRACK_LOADING_H
#define SKIES_SOUND_TRACK_LOADING_H

#include "guest.h"

typedef struct SoundTrackLoading {
    GuestPtr header_00;
    GuestPtr buffer;
    union { int id_08; unsigned int id_08_u32; };
    union { int kind; unsigned int kind_u32; };
    union { int serial; unsigned int serial_u32; };
    unsigned int word_14;
    unsigned int word_18;
    unsigned int word_1C;
    unsigned int word_20;
    unsigned int word_24;
    unsigned int word_28;
    unsigned int word_2C;
    unsigned int word_30;
    union { unsigned int flags_34; int flags_34_s32; };
    unsigned char tail_38[0x4];
} SoundTrackLoading;

_Static_assert(__builtin_offsetof(SoundTrackLoading, header_00) == 0x0, "sound_track_loading +0x0");
_Static_assert(__builtin_offsetof(SoundTrackLoading, buffer) == 0x4, "sound_track_loading +0x4");
_Static_assert(__builtin_offsetof(SoundTrackLoading, id_08) == 0x8, "sound_track_loading +0x8");
_Static_assert(__builtin_offsetof(SoundTrackLoading, kind) == 0xC, "sound_track_loading +0xC");
_Static_assert(__builtin_offsetof(SoundTrackLoading, serial) == 0x10, "sound_track_loading +0x10");
_Static_assert(__builtin_offsetof(SoundTrackLoading, word_14) == 0x14, "sound_track_loading +0x14");
_Static_assert(__builtin_offsetof(SoundTrackLoading, word_18) == 0x18, "sound_track_loading +0x18");
_Static_assert(__builtin_offsetof(SoundTrackLoading, word_1C) == 0x1C, "sound_track_loading +0x1C");
_Static_assert(__builtin_offsetof(SoundTrackLoading, word_20) == 0x20, "sound_track_loading +0x20");
_Static_assert(__builtin_offsetof(SoundTrackLoading, word_24) == 0x24, "sound_track_loading +0x24");
_Static_assert(__builtin_offsetof(SoundTrackLoading, word_28) == 0x28, "sound_track_loading +0x28");
_Static_assert(__builtin_offsetof(SoundTrackLoading, word_2C) == 0x2C, "sound_track_loading +0x2C");
_Static_assert(__builtin_offsetof(SoundTrackLoading, word_30) == 0x30, "sound_track_loading +0x30");
_Static_assert(__builtin_offsetof(SoundTrackLoading, flags_34) == 0x34, "sound_track_loading +0x34");

#endif
