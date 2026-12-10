/*
 * Override for src/matching/fn_8026ED50.c (MusyX stream GetPrivateIndex): walks the
 * stream table as host StreamInfo entries (src/game/include/musyx_stream.h). Retail views
 * streamInfo (lbl_8032C730) as 0x64-byte entries; the table has the host layout
 * (0x70-byte entries), so every entry after the first was read at the wrong place.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Returns the index of the active stream whose id is `arg0`, or -1.
 */

#include "musyx_stream.h"

typedef signed int s32;

s32 fn_8026ED50(u32 arg0) {
    s32 i;

    for (i = 0; i < 64; i++) {
        if (lbl_8032C730[i].state && arg0 == lbl_8032C730[i].streamId) {
            return i;
        }
    }

    return -1;
}
