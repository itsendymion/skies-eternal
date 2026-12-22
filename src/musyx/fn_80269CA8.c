#include "musyx_sequence_types.h"

extern u8 lbl_80347C64;
extern u32 lbl_80347C68;
extern SequenceInstance *lbl_80347C70;

extern int fn_8026D488(int volumeGroup);
extern void fn_8026A844(u32 beatsPerMinute, int sequenceId, int sectionIndex);
extern double fn_802629D0(double value, double divisor);
extern double fn_802623AC(double value);
extern s32 fn_8025A1A4(float value);
extern u32 fn_8026CED0(u32 voiceId);
extern u32 fn_8026DDE4(u32 voiceId);
extern int fn_8026980C(int sectionIndex, u32 deltaTime);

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

static inline u32 HandleNotes(void)
{
    Note *note;
    u32 index;

    for (index = 0; index < 2; ++index) {
        note = lbl_80347C70->notesInUse[index];
        if (note != 0) {
            while (note->endTime <=
                   lbl_80347C70->sections[note->section].time[index].high) {
                fn_8026CED0(note->id);

                if ((lbl_80347C70->notesInUse[index] = note->next) != 0) {
                    lbl_80347C70->notesInUse[index]->previous = 0;
                }
                if ((note->next = lbl_80347C70->keyOffNotes) != 0) {
                    lbl_80347C70->keyOffNotes->previous = note;
                }
                lbl_80347C70->keyOffNotes = note;
                note = lbl_80347C70->notesInUse[index];
                if (note == 0) {
                    break;
                }
            }
        }
    }

    return lbl_80347C70->notesInUse[0] != 0 ||
           lbl_80347C70->notesInUse[1] != 0;
}

static inline void FreeKeyOffNote(Note *note)
{
    if (note->next != 0) {
        note->next->previous = note->previous;
    }
    if (note->previous != 0) {
        note->previous->next = note->next;
    } else {
        lbl_80347C70->keyOffNotes = note->next;
    }
    if ((note->next = lbl_80347C6C) != 0) {
        lbl_80347C6C->previous = note;
    }
    note->previous = 0;
    lbl_80347C6C = note;
}

static inline void HandleKeyOffNotes(void)
{
    Note *note;
    Note *nextNote;

    if (!lbl_80347C70->keyOffCheck) {
        note = lbl_80347C70->keyOffNotes;
        while (note != 0) {
            nextNote = note->next;
            if (note->id != 0xFFFFFFFF &&
                fn_8026DDE4(note->id) == 0xFFFFFFFF) {
                FreeKeyOffNote(note);
            }
            note = nextNote;
        }
    }

    lbl_80347C70->keyOffCheck =
        (lbl_80347C70->keyOffCheck + 1) % 5;
}

void fn_80269CA8(u32 deltaTime)
{
    u32 value;
    u32 section;
    u32 timeIndex;
    u32 eventsActive;
    u32 notesActive;
    SequenceInstance *sequence;
    SequenceInstance *nextSequence;

    if (deltaTime == 0) {
        return;
    }

    for (sequence = lbl_80347C7C; sequence != 0; sequence = nextSequence) {
        nextSequence = sequence->next;
        lbl_80347C70 = sequence;
        lbl_80347C68 = sequence->index;
        lbl_80347C64 = fn_8026D488(sequence->defaultVolumeGroup);

        if (lbl_80347C70->trackSectionTable == 0) {
            HandleMasterTrack(0);
            SetTickDelta(lbl_80347C70->sections, deltaTime);
            eventsActive = fn_8026980C(0, deltaTime);
            notesActive = HandleNotes();
            HandleKeyOffNotes();

            for (section = 0; section < 2; ++section) {
                value = lbl_80347C70->sections[0].time[section].low +
                        lbl_80347C70->sections[0].tickDelta[section].low;
                lbl_80347C70->sections[0].time[section].low = value & 0xFFFF;
                value >>= 16;
                lbl_80347C70->sections[0].time[section].high +=
                    value +
                    lbl_80347C70->sections[0].tickDelta[section].high;
            }
        } else {
            eventsActive = 0;
            for (section = 0; section < 16; ++section) {
                HandleMasterTrack(section);
                SetTickDelta(&lbl_80347C70->sections[section], deltaTime);
                eventsActive |= fn_8026980C(section, deltaTime);
            }
            notesActive = HandleNotes();
            HandleKeyOffNotes();

            for (section = 0; section < 16; ++section) {
                for (timeIndex = 0; timeIndex < 2; ++timeIndex) {
                    value = lbl_80347C70->sections[section]
                                .time[timeIndex]
                                .low +
                            lbl_80347C70->sections[section]
                                .tickDelta[timeIndex]
                                .low;
                    lbl_80347C70->sections[section].time[timeIndex].low =
                        value & 0xFFFF;
                    value >>= 16;
                    lbl_80347C70->sections[section].time[timeIndex].high +=
                        value + lbl_80347C70->sections[section]
                                    .tickDelta[timeIndex]
                                    .high;
                }
            }
        }

        if (eventsActive == 0 && notesActive == 0) {
            if (sequence->previous != 0) {
                sequence->previous->next = nextSequence;
            } else {
                lbl_80347C7C = nextSequence;
            }
            if (nextSequence != 0) {
                nextSequence->previous = sequence->previous;
            }
            ResetNotes(sequence);
            sequence->state = 0;
            sequence->previous = 0;
            if ((sequence->next = lbl_80347C74) != 0) {
                lbl_80347C74->previous = sequence;
            }
            lbl_80347C74 = sequence;
        }
    }
}

#ifdef __vita__
/*
 * For the sound thread (scratch/vita-game/platform/sound_thread.c), called while no tick runs: how
 * many of the next ticks sequence `key` is certain to still be there after, if the game makes no
 * call into MusyX. 0 when it can't be told, -1 when it is gone already. A paused one stays for good. A playing one ends when
 * no section has an event left and no note sounds (above): with an event waiting in a section's
 * list, which is in order of time, it can't end before that section's clock reaches it. A change
 * of tempo within that time ends the certainty there, and so does a fade that stops it
 * (fn_8026CF58), whose time runs from 1 to 0 by its step, at most five times a tick. With no event
 * left, it stays until the clock reaches the end of its last note.
 */
typedef struct {
    float volume, target, start, time, step;
    float pause[5];
    u32 sequenceId;
    u8 sequenceMode, type;
} VitaFader;
extern VitaFader lbl_8032B59C[32];
extern u32 lbl_80347CA8;

/* The ticks before a section's clock, `index` of its two, can reach `until`, or its tempo can change. */
static int ticks_before(const SequenceSection *s, int index, u32 until)
{
    /* a tick runs the sequencer five times with 0x100, and each adds at most this much */
    u32 step = (u32)((float)s->beatsPerMinute * 256.0f * (1.0f / 40960000.0f) * s->speed * (1.0f / 256.0f)) + 2;
    const u32 now = (u32)s->time[index].high;

    if (index != s->timeIndex && (u32)s->tickDelta[index].high + 2 > step) {
        step = (u32)s->tickDelta[index].high + 2; /* the other clock keeps the step it had */
    }
    if (s->masterTrack.base != 0 && s->masterTrack.address->time < until) {
        until = s->masterTrack.address->time;
    }
    if (until <= now || until - now >= 0x7FFFFFFF) {
        return 0;
    }
    until = (until - now - 1) / (5 * step);
    return until > 1000 ? 1000 : (int)until;
}

int vita_sequence_certain(u32 key)
{
    const SequenceInstance *sequence;
    int section, ticks, events = 0, most = 0, limit = 1000;
    u32 i;

    key &= 0x7FFFFFFF;
    for (i = 0; i < 32; ++i) {
        const VitaFader *fader = &lbl_8032B59C[i];
        if ((lbl_80347CA8 >> i & 1) != 0 && fader->sequenceMode != 0 && (fader->sequenceId & 0x7FFFFFFF) == key) {
            const float ticks = fader->time / (fader->step * 5.0f) - 2.0f;
            if (!(ticks >= 1.0f)) {
                return 0;
            }
            if (ticks < (float)limit) {
                limit = (int)ticks;
            }
        }
    }
    for (sequence = lbl_80347C78; sequence != 0; sequence = sequence->next) {
        if (sequence->publicId == key) {
            return limit;
        }
    }
    for (sequence = lbl_80347C7C; sequence != 0 && sequence->publicId != key; sequence = sequence->next) {
    }
    if (sequence == 0) {
        return -1;
    }
    for (section = 0; section < (sequence->trackSectionTable == 0 ? 1 : 16); ++section) {
        const SequenceSection *s = &sequence->sections[section];
        const SequenceEvent *event = s->globalEventRoot;

        if (event == 0) {
            continue;
        }
        events = 1;
        while (event->next != 0) {
            event = event->next;
        }
        ticks = ticks_before(s, s->timeIndex, event->time);
        most = ticks > most ? ticks : most;
    }
    for (section = 0; section < 2 && !events; ++section) {
        const Note *note;
        for (note = sequence->notesInUse[section]; note != 0; note = note->next) {
            ticks = ticks_before(&sequence->sections[note->section], section, note->endTime);
            most = ticks > most ? ticks : most;
        }
    }
    return most < limit ? most : limit;
}
#endif
