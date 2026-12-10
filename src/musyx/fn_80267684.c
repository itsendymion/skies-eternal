#include "musyx_sequence_types.h"

void fn_80267684(u32 sequenceId)
{
    SequenceInstance *sequence;

    if ((sequenceId = GetPrivateId(sequenceId)) == 0xFFFFFFFF) {
        return;
    }

    if ((sequenceId & 0x80000000) == 0) {
        sequence = &lbl_8031ED08[sequenceId];
        switch (sequence->state) {
        case 1:
            if (sequence->previous != 0) {
                sequence->previous->next = sequence->next;
            } else {
                lbl_80347C7C = sequence->next;
            }
            KillNotes(&lbl_8031ED08[sequenceId]);
            ResetNotes(&lbl_8031ED08[sequenceId]);
            break;
        case 2:
            if (sequence->previous != 0) {
                sequence->previous->next = sequence->next;
            } else {
                lbl_80347C78 = sequence->next;
            }
            break;
        }

        if (sequence->next != 0) {
            sequence->next->previous = sequence->previous;
        }
        sequence->state = 0;
        if (lbl_80347C74 != 0) {
            lbl_80347C74->previous = sequence;
        }
        sequence->next = lbl_80347C74;
        sequence->previous = 0;
        lbl_80347C74 = sequence;
    } else {
        sequence = &lbl_8031ED08[sequenceId & ~0x80000000];
        if (sequence->state != 0) {
            sequence->synchronizedSequenceId = 0;
        }
    }
}
