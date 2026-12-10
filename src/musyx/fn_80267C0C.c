#include "musyx_sequence_types.h"

void fn_80267C0C(u32 sequenceId, u32 firstMask, u32 secondMask)
{
    sequenceId = GetPrivateId(sequenceId);
    if (sequenceId == 0xFFFFFFFF) {
        return;
    }

    if ((sequenceId & 0x80000000) == 0) {
        lbl_8031ED08[sequenceId].trackMute[0] = firstMask;
        lbl_8031ED08[sequenceId].trackMute[1] = secondMask;
    } else {
        sequenceId &= ~0x80000000;
        lbl_8031ED08[sequenceId].crossfade.flags |= 0x10;
        lbl_8031ED08[sequenceId].crossfade.secondTrackMute[0] = firstMask;
        lbl_8031ED08[sequenceId].crossfade.secondTrackMute[1] = secondMask;
    }
}
