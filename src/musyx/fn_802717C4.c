/*
 * Override for src/matching/fn_802717C4.c (MusyX sndStreamDeactivate): walks the
 * stream table as host StreamInfo entries (src/game/include/musyx_stream.h). Retail views
 * streamInfo (lbl_8032C730) as 0x64-byte entries with the voice at +0x4C; the table
 * has the host layout (0x70-byte entries, voice at +0x54).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Under the audio lock, stops stream `key` and each stream chained after it
 * (nextStreamHandle): a starting or playing stream has its voice stopped
 * (fn_80279AA8) and moves to state 3.
 */

#include "musyx_stream.h"

typedef signed int s32;

extern void fn_80279AA8(u32 voice);
extern void fn_80285544(void);
extern void fn_8028550C(void);
extern s32 fn_8026ED50(u32 key);

static inline s32 find_local(u32 key) {
    s32 i;

    for (i = 0; i < 64; i++) {
        if (lbl_8032C730[i].state && key == lbl_8032C730[i].streamId) {
            return i;
        }
    }
    return -1;
}

#define STOP_ENTRY(index) \
    if (lbl_8032C730[(index)].state == 1 || \
        lbl_8032C730[(index)].state == 2) { \
        fn_80279AA8(lbl_8032C730[(index)].voice); \
        lbl_8032C730[(index)].state = 3; \
    }

void fn_802717C4(u32 key) {
    u32 i;

    fn_80285544();
    i = find_local(key);
    if (i != -1) {
        STOP_ENTRY(i);
        key = lbl_8032C730[i].nextStreamHandle;
        if (key != -1) {
            u32 i;

            fn_80285544();
            i = find_local(key);
            if (i != -1) {
                STOP_ENTRY(i);
                key = lbl_8032C730[i].nextStreamHandle;
                if (key != -1) {
                    u32 i;

                    fn_80285544();
                    i = find_local(key);
                    if (i != -1) {
                        STOP_ENTRY(i);
                        key = lbl_8032C730[i].nextStreamHandle;
                        if (key != -1) {
                            u32 i;

                            fn_80285544();
                            i = find_local(key);
                            if (i != -1) {
                                STOP_ENTRY(i);
                                key = lbl_8032C730[i].nextStreamHandle;
                                if (key != -1) {
                                    u32 i;

                                    fn_80285544();
                                    i = fn_8026ED50(key);
                                    if (i != -1) {
                                        STOP_ENTRY(i);
                                        key = lbl_8032C730[i].nextStreamHandle;
                                        if (key != -1) {
                                            fn_802717C4(key);
                                        }
                                    }
                                    fn_8028550C();
                                }
                            }
                            fn_8028550C();
                        }
                    }
                    fn_8028550C();
                }
            }
            fn_8028550C();
        }
    }
    fn_8028550C();
}
