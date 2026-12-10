/*
 * Override for src/matching/fn_80267990.c (MusyX seqKillInstancesByGroupID): walks the
 * active and paused sequence lists as host SEQ_INSTANCEs (SequenceInstance,
 * musyx_sequence_types.h) and passes each matching instance's public id to seqStop as
 * the u32 it takes. Retail views the instances as a node with the next pointer at +0x0,
 * the group id at +0xA and the public id at +0xC, declared as a pointer payload; the
 * instances (lbl_8031ED08) have the host layout (groupID at +0x12, publicId at +0x14).
 * Each walk also reads the instance's next link before seqStop, not after: retail
 * reads it after seqStop has pushed the instance onto the free list, so the walk
 * leaves the active list at the first match and never stops the group's later
 * instances. sndPopGroup (fn_8027BA84) relies on this walk to stop the popped group's
 * sequences before sound_track_release frees the bank that holds their songs; a sequence the
 * game has already let go of (a fade-to-stop from sound_request_stop_by_id that has not finished)
 * then kept playing from the freed bank (an ASan use-after-poison in seqHandle).
 * Port rule: preserve retail ABI and data assumptions; "Retail bugs the port
 * must handle" (see docs/override-changes.md).
 *
 * Stops (seqStop fn_80267684) every instance of group `value` (low 16 bits) on the
 * active list (lbl_80347C7C), then on the paused list (lbl_80347C78).
 */

#include "musyx_sequence_types.h"

typedef SequenceInstance Node;

_Static_assert(__builtin_offsetof(SequenceInstance, groupId) == 0x12,
               "host SEQ_INSTANCE.groupID");
_Static_assert(__builtin_offsetof(SequenceInstance, publicId) == 0x14,
               "host SEQ_INSTANCE.publicId");

extern void fn_80267684(u32 sequenceId);

void fn_80267990(u32 value)
{
    {
        u16 key = value;
        Node *node = lbl_80347C7C;
        while (node != 0) {
            Node *next = node->next;
            if (node->groupId == key) fn_80267684(node->publicId);
            node = next;
        }
    }
    {
        Node *node = lbl_80347C78;
        u16 key = value;
        while (node != 0) {
            Node *next = node->next;
            if (node->groupId == key) fn_80267684(node->publicId);
            node = next;
        }
    }
}
