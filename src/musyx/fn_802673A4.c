typedef unsigned char u8;

typedef struct SequenceInstance {
    struct SequenceInstance *next;
    struct SequenceInstance *previous;
    u8 state;
} SequenceInstance;

extern SequenceInstance *lbl_80347C78;
extern SequenceInstance *lbl_80347C7C;

void fn_802673A4(SequenceInstance *sequence)
{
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
}
