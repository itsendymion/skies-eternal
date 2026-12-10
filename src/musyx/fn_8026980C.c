#include "musyx_sequence_types.h"

extern SequenceInstance *lbl_80347C70;
extern u32 lbl_80347C68;

extern SequenceEvent *fn_80268C04(SequenceEvent *event, int sectionIndex,
                                  u32 *loopFlag);
extern SequenceEvent *fn_802689EC(int trackId);
extern void fn_8026A844(u32 beatsPerMinute, int sequenceId, int sectionIndex);
extern double fn_802629D0(double value, double divisor);
extern double fn_802623AC(double value);
extern s32 fn_8025A1A4(float value);

static inline void SetTickDelta(SequenceSection *section, u32 deltaTime)
{
    float tickDelta = (float)section->beatsPerMinute * (float)deltaTime *
                      (1.0f / 40960000.0f);
    tickDelta *= section->speed * (1.0f / 256.0f);

    section->tickDelta[section->timeIndex].low =
        fn_8025A1A4((float)fn_802629D0(tickDelta * 65536.0f, 65536.0f));
    section->tickDelta[section->timeIndex].high =
        (s32)(float)fn_802623AC(tickDelta);
}

static inline void HandleMasterTrack(int sectionIndex_wide)
{ u8 sectionIndex = (u8)sectionIndex_wide; /* skies: narrowed on entry, as on PowerPC */
    SequenceSection *section;

    section = &lbl_80347C70->sections[sectionIndex];
    if (section->masterTrack.base != 0) {
        while (section->masterTrack.address->time != 0xFFFFFFFF) {
            if (section->masterTrack.address->time >
                section->time[section->timeIndex].high) {
                break;
            }

            if ((lbl_80347C70->arrangement->info & 0x40000000) != 0) {
                fn_8026A844(
                    (section->beatsPerMinute =
                         section->masterTrack.address->beatsPerMinute) >> 10,
                    lbl_80347C68, sectionIndex);
            } else {
                fn_8026A844(section->masterTrack.address->beatsPerMinute,
                            lbl_80347C68, sectionIndex);
                section->beatsPerMinute =
                    section->masterTrack.address->beatsPerMinute << 10;
            }

            ++section->masterTrack.address;
        }
    }
}

static inline void RewindMasterTrack(int sectionIndex_wide, u32 deltaTime)
{ u8 sectionIndex = (u8)sectionIndex_wide; /* skies: narrowed on entry, as on PowerPC */
    if (lbl_80347C70->sections[sectionIndex].masterTrack.base == 0) {
        return;
    }
    lbl_80347C70->sections[sectionIndex].masterTrack.address =
        lbl_80347C70->sections[sectionIndex].masterTrack.base;
    HandleMasterTrack(sectionIndex);
    SetTickDelta(lbl_80347C70->sections + sectionIndex, deltaTime);
}

static inline void InsertGlobalEvent(SequenceSection *section,
                                     SequenceEvent *event)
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

static inline u32 GetNextEventTime(SequenceSection *section)
{
    return section->globalEventRoot == 0 ? 0 : section->globalEventRoot->time;
}

static inline SequenceEvent *GetGlobalEvent(SequenceSection *section)
{
    SequenceEvent *event;

    event = section->globalEventRoot;
    if (event != 0 && ((section->globalEventRoot = event->next) != 0)) {
        section->globalEventRoot->previous = 0;
    }
    return event;
}

static inline void InitTrackEventsSection(int sectionIndex_wide)
{ u8 sectionIndex = (u8)sectionIndex_wide; /* skies: narrowed on entry, as on PowerPC */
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
            if (sectionIndex == lbl_80347C70->trackSectionTable[track] &&
                (event = fn_802689EC(track)) != 0) {
                InsertGlobalEvent(lbl_80347C70->sections + sectionIndex, event);
            }
        }
    }
}

int fn_8026980C(int sectionIndex_wide, u32 deltaTime)
{ u8 sectionIndex = (u8)sectionIndex_wide; /* skies: narrowed on entry, as on PowerPC */
    SequenceEvent *event;
    u32 loopFlag;
    SequenceSection *section;

    section = &lbl_80347C70->sections[sectionIndex];
    loopFlag = 0;

    while (GetNextEventTime(section) <=
           section->time[section->timeIndex].high) {
        if ((event = GetGlobalEvent(section)) == 0) {
            if (!loopFlag) {
                return 0;
            }

            loopFlag = 0;
            section->timeIndex ^= 1;
            section->time[section->timeIndex].high =
                lbl_80347C70->arrangement->loopPoint[sectionIndex];
            section->time[section->timeIndex].low =
                section->time[section->timeIndex ^ 1].low;
            RewindMasterTrack(sectionIndex, deltaTime);
            section->loopCount += 1;
            InitTrackEventsSection(sectionIndex);
            continue;
        }

        if ((event = fn_80268C04(event, sectionIndex, &loopFlag)) != 0) {
            InsertGlobalEvent(section, event);
        }
    }

    return 1;
}
