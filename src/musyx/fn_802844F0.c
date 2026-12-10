/*
 * Override for src/matching/fn_802844F0.c (MusyX aramUploadData): copies into
 * aurora's ARAM at once with a host pointer, and queues the completion callback as
 * an interrupt. See musyx_aram.h.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Retail queues an ARQ request that stores `mram` as a u32 and spins while its
 * queue holds 16 requests. Every transfer MusyX makes is main memory to ARAM.
 */

#include "musyx_aram.h"


#define MAX_IN_FLIGHT 64

typedef struct Completion {
    AramCallback callback;
    u32 user;
} Completion;

volatile u32 skies_aram_pending;
volatile u32 skies_aram_completed;

static Completion completions[MAX_IN_FLIGHT];
static u32 next_completion;

static void complete(void *context) {
    Completion *completion = context;
    completion->callback(completion->user);
    skies_aram_pending--;
    skies_aram_completed++;
}

void fn_802844F0(void *mram, u32 aram, u32 length, u32 high_priority, AramCallback callback, u32 user)
{
    (void)high_priority;
    skies_aram_write(aram, mram, length);
    if (callback != 0) {
        Completion *completion;
        if (skies_aram_pending >= MAX_IN_FLIGHT) {
            skies_trap("fn_802844F0 (more than 64 ARAM transfers waiting for their callbacks)");
        }
        completion = &completions[next_completion];
        next_completion = (next_completion + 1) % MAX_IN_FLIGHT;
        completion->callback = callback;
        completion->user = user;
        skies_aram_pending++;
        skies_interrupt_post(complete, completion);
    }
}
