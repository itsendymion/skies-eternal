#include "musyx_sequence_types.h"

extern Note lbl_8031D908[];
extern u16 lbl_8032B048[][16];
extern u32 lbl_80347C60;

static inline void ClearNotes(void)
{
    Note *lastNote;
    s32 note;

    lastNote = 0;
    lbl_80347C6C = &lbl_8031D908[0];
    for (note = 0; note < 256; ++note) {
        lbl_8031D908[note].previous = lastNote;
        if (lastNote != 0) {
            lastNote->next = &lbl_8031D908[note];
        }
        lastNote = &lbl_8031D908[note];
    }
    lastNote->next = 0;
}

static inline void InitPublicIds(void)
{
    lbl_80347C60 = 0;
}

void fn_8026A69C(void)
{
    u32 sequence;
    u32 channel;

    lbl_80347C7C = 0;
    lbl_80347C78 = 0;
    for (sequence = 0; sequence < 8; ++sequence) {
        if (sequence == 0) {
            lbl_80347C74 = &lbl_8031ED08[sequence];
            lbl_8031ED08[sequence].previous = 0;
        } else {
            lbl_8031ED08[sequence - 1].next = &lbl_8031ED08[sequence];
            lbl_8031ED08[sequence].previous = &lbl_8031ED08[sequence - 1];
        }
        lbl_8031ED08[sequence].index = sequence;
        lbl_8031ED08[sequence].state = 0;
        for (channel = 0; channel < 16; ++channel) {
            lbl_8032B048[sequence][channel] = 0xFFFF;
        }
    }
    lbl_8031ED08[sequence - 1].next = 0;
    ClearNotes();
    InitPublicIds();
}
