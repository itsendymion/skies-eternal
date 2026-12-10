#include "musyx_sequence_types.h"

void fn_80267B04(u32 sequenceId)
{
    SequenceInstance *sequence;

    sequenceId = GetPrivateId(sequenceId);
    if ((sequenceId & 0x80000000) == 0) {
        sequence = &lbl_8031ED08[sequenceId];
        if (sequence->state == 2) {
            if (sequence->previous != 0) {
                sequence->previous->next = sequence->next;
            } else {
                lbl_80347C78 = sequence->next;
            }
            if (sequence->next != 0) {
                sequence->next->previous = sequence->previous;
            }
            if ((sequence->next = lbl_80347C7C) != 0) {
                lbl_80347C7C->previous = sequence;
            }
            sequence->previous = 0;
            lbl_80347C7C = sequence;
            sequence->state = 1;
        }
    } else {
        lbl_8031ED08[sequenceId & ~0x80000000].crossfade.flags &= ~8;
    }
}
