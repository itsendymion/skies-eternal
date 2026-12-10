#include "musyx_sequence_types.h"

extern SequenceInstance *lbl_80347C70;
extern SequenceEvent *fn_802689EC(int trackId);

static inline void InsertGlobalEvent(SequenceSection *section, SequenceEvent *event)
{
    SequenceEvent *entry;
    SequenceEvent *previous;

    previous = 0;
    entry = section->globalEventRoot;
    for (; entry != 0; previous = entry, entry = entry->next) {
        if (entry->time > event->time) {
            event->next = entry;
            event->previous = previous;
            if (previous != 0) {
                previous->next = event;
            } else {
                section->globalEventRoot = event;
            }
            entry->previous = event;
            return;
        }
    }

    event->previous = previous;
    if (previous != 0) {
        previous->next = event;
    } else {
        section->globalEventRoot = event;
    }
    event->next = 0;
}

void fn_80269698(void)
{
    u32 track;
    SequenceEvent *event;

    if (lbl_80347C70->trackSectionTable == 0) {
        for (track = 0; track < 64; ++track) {
            if ((event = fn_802689EC(track)) != 0) {
                InsertGlobalEvent(lbl_80347C70->sections, event);
            }
        }
    } else {
        for (track = 0; track < 64; ++track) {
            if ((event = fn_802689EC(track)) != 0) {
                InsertGlobalEvent(
                    lbl_80347C70->sections + lbl_80347C70->trackSectionTable[track], event);
            }
        }
    }
}
