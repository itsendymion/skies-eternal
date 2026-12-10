/*
 * MusyX's ARAM transfer layer on the host (overrides fn_802844F0, fn_802846CC,
 * fn_802846E4, fn_802849F4 and fn_80284114).
 *
 * Retail queues transfers as ARQ requests in two 16-entry queues (lbl_80342278,
 * lbl_803424FC). The units that build them, the ARQ completion fn_80284450 and the
 * busy-wait fn_802846CC each describe those queues with a different struct, which
 * agree only at 32-bit pointer width, and pass main-memory addresses as u32. The
 * host copies into aurora's emulated ARAM at once instead, with full pointers, and
 * queues the caller's completion callback as an interrupt so it still arrives
 * after the call returns, as a DMA completion would. The queues themselves are no
 * longer used.
 */

#ifndef SKIES_MUSYX_ARAM_H
#define SKIES_MUSYX_ARAM_H

typedef unsigned char u8;
typedef signed short s16;
typedef unsigned int u32;

typedef void (*AramCallback)(u32 user);

/* aramUploadData */
extern void fn_802844F0(void *mram, u32 aram, u32 length, u32 high_priority, AramCallback callback, u32 user);

/* Transfers whose callback has not run yet, and callbacks run so far (defined in
 * fn_802844F0.c). */
extern volatile u32 skies_aram_pending;
extern volatile u32 skies_aram_completed;

/* The platform's interrupt queue (src/host/platform.h). */
typedef void (*SkiesInterruptHandler)(void *context);
extern void skies_interrupt_post(SkiesInterruptHandler handler, void *context);
extern void skies_interrupt_poll(void);
extern void skies_trap(const char *name);
extern void skies_aram_write(u32 aram, const void *source, u32 length);

#endif
