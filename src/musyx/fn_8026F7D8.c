/*
 * Override for src/matching/fn_8026F7D8.c (MusyX sndStreamADPCMParameter): walks the
 * stream table as host StreamInfo entries (src/game/include/musyx_stream.h). Retail views
 * streamInfo (lbl_8032C730) as 0x64-byte entries with the ADPCM coefficient count at
 * +0x24 and the coefficients at +0x2C; the table has the host layout (0x70-byte
 * entries: ADPCM info at +0x2C, coefficients at +0x34).
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Under the audio lock, copies the eight ADPCM coefficient pairs into stream `key`
 * and each stream chained after it (nextStreamHandle), setting the count to 8.
 */

#include "musyx_stream.h"

typedef signed int s32;

typedef struct Pair8026F7D8 {
    s16 first;
    s16 second;
} Pair8026F7D8;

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

#define COPY_ENTRY(index, source) \
    for (j = 0; j < 8; j++) { \
        lbl_8032C730[(index)].adpcm.coefficients[j][0] = (source)[j].first; \
        lbl_8032C730[(index)].adpcm.coefficients[j][1] = (source)[j].second; \
    } \
    lbl_8032C730[(index)].adpcm.coefficientCount = 8

void fn_8026F7D8(u32 key, Pair8026F7D8 *values) {
    u32 i;
    s32 j;
    fn_80285544();
    i = find_local(key);
    if (i != -1) {
        COPY_ENTRY(i, values);
        key = lbl_8032C730[i].nextStreamHandle;
        if (key != -1) {
            u32 i;
            s32 j;

            fn_80285544();
            i = find_local(key);
            if (i != -1) {
                COPY_ENTRY(i, values);
                key = lbl_8032C730[i].nextStreamHandle;
                if (key != -1) {
                    u32 i;
                    s32 j;

                    fn_80285544();
                    i = find_local(key);
                    if (i != -1) {
                        COPY_ENTRY(i, values);
                        key = lbl_8032C730[i].nextStreamHandle;
                        if (key != -1) {
                            u32 i;
                            s32 j;

                            fn_80285544();
                            i = fn_8026ED50(key);
                            if (i != -1) {
                                COPY_ENTRY(i, values);
                                key = lbl_8032C730[i].nextStreamHandle;
                                if (key != -1) {
                                    fn_8026F7D8(key, values);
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
