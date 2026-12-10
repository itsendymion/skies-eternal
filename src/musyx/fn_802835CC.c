/*
 * Override for src/matching/fn_802835CC.c (MusyX hwInit): clears the message callback
 * slot (lbl_80347D90) as the function pointer it holds on the host, and passes the
 * flags to the AI setup (fn_802851E0) as the u32 it takes. Retail declares the slot
 * as a u32, which on the host cleared only half of the 8-byte pointer.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Resets the frame counters and message callback, starts the audio DMA with the
 * frame callback fn_80283478, initializes DSP control (fn_8027C028) for the voice and
 * studio counts with surround from flag bit 0, then ARAM (fn_8028532C); returns 0 on
 * success and -1 when any step fails.
 */

typedef unsigned char u8;
typedef unsigned int u32;

typedef int (*Fn8027EFACCallback)(u32 value, u32 field);

extern u8 lbl_80347DC6;
extern u8 lbl_80347DC7;
extern Fn8027EFACCallback lbl_80347D90;

extern void fn_80283478(void);
extern void fn_802854DC(void);
extern u32 fn_802851E0(void (*arg0)(void), u32 arg1, u32 *arg2);
extern u32 fn_8027C028(u8 arg0, u8 arg1, u8 arg2);
extern u32 fn_8028532C(u32 arg0);
extern void fn_8028550C(void);
extern void fn_802852A8(void);

int fn_802835CC(u32 *arg0, u32 arg1, u32 arg2, u32 arg3) {
    u8 enabled;

    fn_802854DC();
    lbl_80347DC7 = 0;
    lbl_80347DC6 = 0;
    lbl_80347D90 = 0;

    if (fn_802851E0(fn_80283478, arg3, arg0) != 0) {
        enabled = arg3 & 1;
        if (fn_8027C028((u8)arg1, (u8)arg2, enabled) != 0) {
            if (fn_8028532C(arg3) != 0) {
                fn_8028550C();
                fn_802852A8();
                return 0;
            }
        }
    }

    return -1;
}
