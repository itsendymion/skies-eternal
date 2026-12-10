/*
 * Override for src/matching/fn_8028541C.c (MusyX salCtrlDsp): mails the command
 * list's address as a guest address. The decomp mails (u32)lbl_80347D78, the low
 * half of a host pointer on a 64-bit host, and the host DSP takes any word but
 * 0xBABExxxx as the address mail, which such a half could be and a guest address in
 * MEM1 never is. The list's buffer lbl_80347D78 is the host pointer fn_8027C028
 * stores (config/retail_data.json), a heap block in MEM1, so it has a guest address
 * (guest.h). The host DSP (src/host/dsp.c) runs the list when the address
 * arrives, placing the other (u32)pointer addresses in it within MEM1.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Builds the frame's DSP command list, then mails its first part's size (0xBABExxxx)
 * and its address to the DSP, waiting for each mail to be read.
 */

#include "guest.h"

typedef unsigned short u16;
typedef unsigned int u32;

extern u16 lbl_80347D74;
extern void *lbl_80347D78;
extern u32 lbl_80347E00;

extern u32 fn_80285490(void);
extern void skies_musyx_delay_trace(u32 delay);
extern void fn_8027CDF4(void *arg0, u32 arg1);
extern void fn_80231A18(void);
extern u32 fn_80243DF8(void);
extern void fn_80243E30(u32 arg0);

/*
 * fn_8028541C: MusyX salCtrlDsp: builds a sound frame's DSP command list and mails it.
 *
 * Game: one MusyX sound frame (160 samples): everything the player hears goes through it.
 * In: an argument passed on to the list builder fn_8027CDF4 with the frame's delay
 *   (fn_80285490).
 * Out: nothing.
 * Side effects: builds the command list into lbl_80347D78; mails its first part's size
 *   (0xBABExxxx) and its guest address to the DSP, waiting for each mail; the host DSP
 *   (src/host/dsp.c) runs the list.
 * Confirmed: breakpoint counts in Dolphin and the port: in Dolphin it ran for every AI DMA
 *   interrupt (2003 of 2003), in the port for 61% until interrupts were delivered one at a
 *   time (docs/lessons-learned.md; docs/decisions/0006-musyx-over-host-dsp.md); docs/audio.md,
 *   "The host DSP".
 */
void fn_8028541C(void *arg0) {
    u32 token;
    u32 delay = fn_80285490();

    skies_musyx_delay_trace(delay);
    fn_8027CDF4(arg0, delay);
    token = GUEST(lbl_80347D78);
    lbl_80347E00 = 0;
    fn_80231A18();
    fn_80243E30(lbl_80347D74 | 0xBABE0000);
    while (fn_80243DF8() != 0) {
    }
    fn_80243E30(token);
    while (fn_80243DF8() != 0) {
    }
}
