/* MusyX sequencer event dispatch adapted to the retail symbol identities. */
#include "musyx_sequence_types.h"

#define CLAMP(value, minimum, maximum)                                      \
    ((value) > (maximum) ? (maximum)                                       \
                         : (value) < (minimum) ? (minimum) : (value))
#define ARRANGEMENT_ADDRESS(arrangement, offset)                            \
    ((void *)((char *)(arrangement) + (offset) /* skies: pointer sum */))

typedef struct SequencePattern {
    u32 headerLength;
    u32 pitchBend;
    u32 modulation;
    u32 noteData;
} SequencePattern;

typedef struct InitialTimeDelay {
    u8 music;
    u8 effects;
} InitialTimeDelay;

extern u8 lbl_80347C64;
extern u32 lbl_80347C68;
extern SequenceInstance *lbl_80347C70;
extern u16 lbl_8032B048[][16];
extern InitialTimeDelay lbl_8032BDDC[];

extern void fn_8028161C(int controller, int channel, int set, int value);
extern void fn_80281D48(int channel, int set, u32 coldReset);
extern void fn_80281C24(int controller, int channel, int set, int value);
extern u32 fn_8026CED0(u32 voiceId);
extern u32 fn_8026B1F0(int macroId, int priority, int maxVoices,
                       int key, int volume, int panning, int midiChannel,
                       int midiSet, int section, int step, int trackId,
                       int volumeGroup, int priorityOffset, int studio,
                       u32 initialTimeDelay);
extern void fn_80267E94(Crossfade *crossfade, u32 *newSequenceId,
                        int interruptCall);
extern SequenceEvent *fn_802689EC(int trackId);

static inline void ChangeProgram(SequenceInstance *sequence, int program_wide,
                                 int midiChannel_wide)
{ u8 program = (u8)program_wide; u8 midiChannel = (u8)midiChannel_wide; /* skies: narrowed on entry, as on PowerPC */
    lbl_8032B048[lbl_80347C68][midiChannel] = 0xFFFF;
    if (midiChannel != 9) {
        program = sequence->normalTranslation[program];
        if (program == 0xFF) {
            return;
        }
        sequence->programState[midiChannel].macroId =
            sequence->normalPages[program].macro;
        sequence->programState[midiChannel].priority =
            sequence->normalPages[program].priority;
        sequence->programState[midiChannel].maxVoices =
            sequence->normalPages[program].maxVoices;
        return;
    }

    program = sequence->drumTranslation[program];
    if (program == 0xFF) {
        return;
    }
    sequence->programState[midiChannel].macroId =
        sequence->drumPages[program].macro;
    sequence->programState[midiChannel].priority =
        sequence->drumPages[program].priority;
    sequence->programState[midiChannel].maxVoices =
        sequence->drumPages[program].maxVoices;
}

static inline Note *AllocateNote(u32 endTime, int section_wide)
{ u8 section = (u8)section_wide; /* skies: narrowed on entry, as on PowerPC */
    Note *note;
    Note *entry;
    Note *previous;

    if ((note = lbl_80347C6C) != 0) {
        if ((lbl_80347C6C = note->next) != 0) {
            lbl_80347C6C->previous = 0;
        }
        note->endTime = endTime;
        note->section = section;
        note->timeIndex = lbl_80347C70->sections[section].timeIndex;
        previous = 0;
        for (entry = lbl_80347C70->notesInUse[note->timeIndex]; entry != 0;
             entry = entry->next) {
            if (entry->endTime > note->endTime) {
                note->next = entry;
                note->previous = previous;
                if (previous != 0) {
                    previous->next = note;
                } else {
                    lbl_80347C70->notesInUse[note->timeIndex] = note;
                }
                entry->previous = note;
                return note;
            }
            previous = entry;
        }
        note->previous = previous;
        if (previous != 0) {
            previous->next = note;
        } else {
            lbl_80347C70->notesInUse[note->timeIndex] = note;
        }
        note->next = 0;
    }
    return note;
}

static inline void FreeNote(Note *note)
{
    if (note->next != 0) {
        note->next->previous = note->previous;
    }
    if (note->previous != 0) {
        note->previous->next = note->next;
    } else {
        lbl_80347C70->notesInUse[note->timeIndex] = note->next;
    }
    if ((note->next = lbl_80347C6C) != 0) {
        lbl_80347C6C->previous = note;
    }
    note->previous = 0;
    lbl_80347C6C = note;
}

static inline void KeyOffNotes(void)
{
    Note *note;
    Note *nextNote;
    u32 index;

    for (index = 0; index < 2; ++index) {
        note = lbl_80347C70->notesInUse[index];
        while (note != 0) {
            nextNote = note->next;
            fn_8026CED0(note->id);
            if ((lbl_80347C70->notesInUse[index] = note->next) != 0) {
                lbl_80347C70->notesInUse[index]->previous = 0;
            }
            if ((note->next = lbl_80347C70->keyOffNotes) != 0) {
                lbl_80347C70->keyOffNotes->previous = note;
            }
            lbl_80347C70->keyOffNotes = note;
            note = nextNote;
        }
    }
}

static inline u8 *GetStreamValue(u8 *stream, u16 *deltaTime,
                                 s16 *deltaData)
{
    u8 first;
    u8 second;
    s16 value;

    first = stream[0];
    second = stream[1];
    if (first == 0x80 && second == 0) {
        return 0;
    }
    if ((first & 0x80) != 0) {
        *deltaTime = (((u16)first & 0x7F) << 8) | second;
        stream += 2;
    } else {
        *deltaTime = first;
        stream += 1;
    }

    first = stream[0];
    second = stream[1];
    if ((first & 0x80) != 0) {
        value = (((u16)first & 0x7F) << 8) | second;
        value |= (value & 0x4000) << 1;
        *deltaData = value;
        stream += 2;
    } else {
        first |= (first & 0x40) << 1;
        *deltaData = (s8)first;
        stream += 1;
    }
    return stream;
}

static inline void InitStream(SequenceStream *stream, u32 streamOffset)
{
    u16 delta;

    if (streamOffset != 0) {
        if ((stream->nextAddress = GetStreamValue(
                 ARRANGEMENT_ADDRESS(lbl_80347C70->arrangement, streamOffset),
                 &delta, &stream->nextDelta)) != 0) {
            stream->nextTime = delta;
        } else {
            stream->nextTime = 0x7FFFFFFF;
        }
    } else {
        stream->nextTime = 0x7FFFFFFF;
    }
}

static inline u16 HandleStream(SequenceStream *stream)
{
    u16 delta;

    stream->value += stream->nextDelta;
    if (stream->nextAddress != 0) {
        if ((stream->nextAddress = GetStreamValue(
                 stream->nextAddress, &delta, &stream->nextDelta)) != 0) {
            stream->nextTime += delta;
        } else {
            stream->nextTime = 0x7FFFFFFF;
        }
    } else {
        stream->nextTime = 0x7FFFFFFF;
    }
    return stream->value;
}

SequenceEvent *fn_80268C04(SequenceEvent *event, int sectionIndex_wide,
                           u32 *loopFlag)
{ u8 sectionIndex = (u8)sectionIndex_wide; /* skies: narrowed on entry, as on PowerPC */
    CurrentPattern *patternBase;
    NoteData *noteData;
    s32 velocity;
    s32 key;
    u8 midiChannel;
    u16 macroId;
    Note *note;
    TrackEntry *trackEntry;
    CurrentPattern *pattern;
    u32 *patternTable;
    SequencePattern *patternData;

    switch (event->type) {
    case 4:
        trackEntry = event->info.trackAddress;
        pattern = &lbl_80347C70->patterns[event->trackId];
        patternTable = ARRANGEMENT_ADDRESS(
            lbl_80347C70->arrangement,
            lbl_80347C70->arrangement->patternTable);
        patternData = ARRANGEMENT_ADDRESS(
            lbl_80347C70->arrangement, patternTable[trackEntry->pattern]);
        pattern->address = (NoteData *)&patternData->noteData;
        pattern->lengthTime = 0;
        pattern->baseTime = trackEntry->time;
        pattern->patternInfo = trackEntry;
        InitStream(&pattern->pitchBend, patternData->pitchBend);
        pattern->pitchBend.value = 0x2000;
        InitStream(&pattern->modulation, patternData->modulation);
        pattern->modulation.value = 0;
        pattern->midiChannel =
            ((u8 *)ARRANGEMENT_ADDRESS(
                lbl_80347C70->arrangement,
                lbl_80347C70->arrangement->trackMidiTable))[event->trackId];
        if (trackEntry->programChange != 0xFF) {
            ChangeProgram(lbl_80347C70, trackEntry->programChange,
                          pattern->midiChannel);
        }
        if (trackEntry->velocity != 0xFF) {
            fn_8028161C(7, pattern->midiChannel, lbl_80347C68,
                        trackEntry->velocity);
        }
        break;

    case 0:
        noteData = event->info.pattern.address;
        patternBase = event->info.pattern.base;
        key = noteData->key;
        velocity = noteData->velocity;
        midiChannel = patternBase->midiChannel;

        if ((key & 0x80) != 0) {
            switch (velocity) {
            case 0:
                ChangeProgram(lbl_80347C70, key & 0x7F, midiChannel);
                break;
            case 1:
                fn_8028161C(0x82, midiChannel, lbl_80347C68, key & 0x7F);
                break;
            default:
                if ((velocity & 0x80) != 0x80) {
                    break;
                }
                switch (velocity & 0x7F) {
                case 0x68:
                    if (lbl_80347C70->synchronizeActive) {
                        fn_80267E94(
                            &lbl_80347C70->crossfade,
                            lbl_80347C70->synchronizedSequenceId, 1);
                        lbl_80347C70->synchronizeActive = 0;
                    }
                    break;
                case 0x69:
                    lbl_8032B048[lbl_80347C68][midiChannel] = key & 0x7F;
                    break;
                case 0x6A:
                    lbl_8032B048[lbl_80347C68][midiChannel] =
                        (key & 0x7F) + 0x80;
                    break;
                case 0x79:
                    fn_80281D48(midiChannel, lbl_80347C68, 0);
                    break;
                case 0x7B:
                    KeyOffNotes();
                    break;
                default:
                    fn_8028161C(velocity & 0x7F, midiChannel,
                                lbl_80347C68, key & 0x7F);
                    break;
                }
            }
            break;
        }

        if ((lbl_80347C70->trackMute[event->trackId / 32] &
             (1 << (event->trackId & 0x1F))) != 0) {
            if ((macroId = lbl_80347C70->programState[midiChannel].macroId) !=
                0xFFFF) {
                key += patternBase->patternInfo->transpose;
                key = CLAMP(key, 0, 0x7F);
                velocity += patternBase->patternInfo->velocityAdd;
                velocity = CLAMP(velocity, 0, 0x7F);
                if ((note = AllocateNote(event->time + noteData->length,
                                         sectionIndex)) != 0) {
                    if ((note->id = fn_8026B1F0(
                             macroId,
                             lbl_80347C70->programState[midiChannel].priority,
                             lbl_80347C70
                                 ->programState[midiChannel]
                                 .maxVoices,
                             key, velocity, 64, midiChannel, lbl_80347C68,
                             sectionIndex, 0, event->trackId,
                             lbl_80347C70->trackVolumeGroup[event->trackId],
                             lbl_80347C64 ? -1 : 0,
                             lbl_80347C70->defaultStudio,
                             lbl_8032BDDC[lbl_80347C70->defaultStudio]
                                 .music)) == 0xFFFFFFFF) {
                        FreeNote(note);
                    }
                }
            }
        }
        break;

    case 2:
        patternBase = event->info.pattern.base;
        fn_80281C24(0x80, patternBase->midiChannel, lbl_80347C68,
                    HandleStream(&patternBase->pitchBend));
        break;

    case 1:
        patternBase = event->info.pattern.base;
        fn_80281C24(1, patternBase->midiChannel, lbl_80347C68,
                    HandleStream(&patternBase->modulation));
        break;

    case 3:
        *loopFlag |= 1;
        return 0;
    }

    return fn_802689EC(event->trackId);
}
