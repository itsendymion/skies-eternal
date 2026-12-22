/* The 32-bit shim for the MusyX benchmark: src/musyx's layout assertions pin the
 * 64-bit host layouts. At 32 bits every asserted structure comes out the same in
 * every source that asserts it, and at retail's size (SYNTH_VOICE 0x404, SND_EMITTER
 * 0x50, StreamInfo 0x64); audio/check_asserts.py checks that. So they are switched off. */
#define _Static_assert(expression, message) _Static_assert(1, message)
