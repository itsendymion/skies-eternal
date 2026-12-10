#include "musyx_sequence_types.h"

void fn_80267408(u32 sequenceId)
{
    SequenceInstance *sequence;

    sequenceId = GetPrivateId(sequenceId);
    if (sequenceId == 0xFFFFFFFF) {
        return;
    }

    if ((sequenceId & 0x80000000) == 0) {
        sequence = &lbl_8031ED08[sequenceId];
        if (sequence->state == 1) {
            if (sequence->previous != 0) {
                sequence->previous->next = sequence->next;
            } else {
                lbl_80347C7C = sequence->next;
            }
            if (sequence->next != 0) {
                sequence->next->previous = sequence->previous;
            }
            if ((sequence->next = lbl_80347C78) != 0) {
                lbl_80347C78->previous = sequence;
            }
            sequence->previous = 0;
            lbl_80347C78 = sequence;
            sequence->state = 2;
            KillNotes(sequence);
            ResetNotes(sequence);
        }
    } else {
        sequence = &lbl_8031ED08[sequenceId & ~0x80000000];
        if (sequence->state != 0) {
            sequence->crossfade.flags |= 8;
        }
    }
}
