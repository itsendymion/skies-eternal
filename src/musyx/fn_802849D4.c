/*
 * aramGetZeroBuffer: the ARAM address of the DSP's buffer of silence.
 *
 * Game: MusyX's salInitDspCtrl keeps it as dspARAMZeroBuffer, and the port's sample setup
 *   (fn_8027C028) stores it too.
 * In: none.
 * Out: ARGetBaseAddress's result (fn_802421B8: 0x4000 on the host, src/host/audio.c).
 * Side effects: none.
 * Confirmed: retail tail-calls fn_802421B8, so its r3 is the result; MusyX's hardware.h
 *   declares `u32 aramGetZeroBuffer(void)`. The copy was declared void and returned it only
 *   while the host compiler made the same tail call; it returns it outright since the function
 *   trace build (docs/lessons-learned.md, "Host runtime and aurora"; 2026-11-16).
 */
typedef unsigned int u32;

extern u32 fn_802421B8(void);

u32 fn_802849D4(void) {
    return fn_802421B8();
}
