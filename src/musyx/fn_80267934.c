/*
 * Override for src/matching/fn_80267934.c (MusyX seqKillAllInstances): walks the
 * active and paused sequence lists as host SEQ_INSTANCEs (SequenceInstance,
 * musyx_sequence_types.h) and passes each instance's public id to seqStop as the u32
 * it takes. Retail views the instances as a node with the next pointer at +0x0 and the
 * public id at +0xC, declared as a pointer payload; the instances (lbl_8031ED08) have
 * the host layout (publicId at +0x14).
 * Each walk also reads the instance's next link before seqStop, not after: retail
 * reads it after seqStop has pushed the instance onto the free list, so only the
 * first instance of each list is stopped. sndSeqStopAll (fn_8026DE24, from the sound
 * manager's audio_manager_stream_shutdown) then left sequences playing that the game no longer tracks,
 * which read their songs from banks the game frees next (as fn_80267990).
 * Port rule: preserve retail ABI and data assumptions; "Retail bugs the port
 * must handle" (see docs/override-changes.md).
 *
 * Stops (seqStop fn_80267684) every instance on the active list (lbl_80347C7C), then
 * every instance on the paused list (lbl_80347C78).
 */

#include "musyx_sequence_types.h"

typedef SequenceInstance Node;

_Static_assert(__builtin_offsetof(SequenceInstance, publicId) == 0x14,
               "host SEQ_INSTANCE.publicId");

extern void fn_80267684(u32 sequenceId);

void fn_80267934(void)
{
    Node *node;
    Node *next;
    node = lbl_80347C7C;
    while (node != 0) {
        next = node->next;
        fn_80267684(node->publicId);
        node = next;
    }
    node = lbl_80347C78;
    while (node != 0) {
        next = node->next;
        fn_80267684(node->publicId);
        node = next;
    }
}
