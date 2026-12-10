/*
 * hwTransAddr: the address the DSP reads a sample bank at.
 *
 * Game: MusyX calls it on each sample bank it loads (InsertSamples, s_data.c) and stores
 *   the result as the bank's base; on the GameCube the bank already sits at its ARAM
 *   address, so the address comes back as it went in.
 * In: samples, the bank's address.
 * Out: samples, unchanged.
 * Side effects: none.
 * Confirmed: retail is a lone `blr` (4 bytes, config/GEAE8P/symbols.txt), so r3, the
 *   argument, is the result; MusyX's own hardware.h declares `void *hwTransAddr(void *)`.
 *   The decomp's copy was `void fn_80284208(void)`, which worked only while the host
 *   compiler left the argument register alone: the function trace build's wrapper
 *   (docs/coverage.md) did not, and a bank loaded at 0x8, crashing the next sample copy
 *   (Mac run of the shop session with --knock-out, 2026-11-16; docs/lessons-learned.md).
 */
void *fn_80284208(void *samples) {
    return samples;
}
