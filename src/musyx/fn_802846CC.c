/*
 * Override for src/matching/fn_802846CC.c (MusyX aramSyncTransferQueue): waits for
 * the transfers' callbacks, delivering interrupts as it spins. Retail spins on the
 * low-priority queue's count at byte 0x281, a 32-bit layout. See musyx_aram.h.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * A poll delivers every queued callback, so a poll that runs none means interrupts
 * are disabled here. Retail would spin forever; the host stops with the reason.
 */

#include "musyx_aram.h"

void fn_802846CC(void)
{
    while (skies_aram_pending != 0) {
        u32 completed = skies_aram_completed;
        skies_interrupt_poll();
        if (skies_aram_completed == completed) {
            skies_trap("fn_802846CC (waiting for ARAM transfers with interrupts disabled)");
        }
    }
}
