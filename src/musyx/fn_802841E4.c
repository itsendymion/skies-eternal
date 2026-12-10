/*
 * hwGetStreamPlayBuffer: the ARAM address a stream plays from.
 *
 * Game: MusyX's stream update (streamHandle) starts a stream voice at this address.
 * In: object, the hardware stream handle.
 * Out: aramGetStreamBufferAddress's result (fn_80284F94 with no length wanted), as a pointer.
 * Side effects: none.
 * Confirmed: retail tail-calls fn_80284F94, so its r3 is the result; MusyX's hardware.h
 *   declares `void *hwGetStreamPlayBuffer(u32)` and both callers store it. The copy was
 *   declared void and returned it only while the host compiler made the same tail call; it
 *   returns it outright since the function trace build (docs/lessons-learned.md, "Host
 *   runtime and aurora"; 2026-11-16).
 */
typedef unsigned int u32;

extern u32 fn_80284F94(int index_wide, u32 *value_out);

void *fn_802841E4(void *object) {
    return (void *)(__UINTPTR_TYPE__)fn_80284F94((int)(__UINTPTR_TYPE__)object, 0);
}
