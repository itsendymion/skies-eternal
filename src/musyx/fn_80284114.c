/*
 * Override for src/matching/fn_80284114.c (MusyX stream upload): computes the
 * main-memory address with pointer arithmetic. Retail adds the offset to the
 * buffer as a u32, which truncates a host pointer.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Aligns the range to 32 bytes, flushes it and uploads it to the stream's ARAM
 * buffer at the same offset, high priority, with the caller's callback.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_aram.h"

extern u32 fn_80284F94(u8 stream_handle, u32 *length);
extern void fn_80232E94(void *address, u32 length);

void fn_80284114(void *base, u32 offset, u32 bytes, int stream_handle_wide, AramCallback callback, u32 user)
{
    u8 stream_handle = (u8)stream_handle_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 audio_address;
    u32 length;
    u8 *main_address;

    audio_address = fn_80284F94(stream_handle, &length);
    bytes += offset & 31;
    offset &= ~31u;
    bytes = (bytes + 31) & ~31u;
    main_address = (u8 *)base + offset;
    fn_80232E94(main_address, bytes);
    fn_802844F0(main_address, audio_address + offset, bytes, 1, callback, user);
}
