#ifndef MUSYX_SEQUENCE_TYPES_H
#define MUSYX_SEQUENCE_TYPES_H

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct Page {
    u16 macro;
    u8 priority;
    u8 maxVoices;
    u8 index;
    u8 reserved;
} Page;

typedef struct Arrangement {
    u32 trackTable;
    u32 patternTable;
    u32 trackMidiTable;
    u32 masterTrack;
    u32 info;
    u32 loopPoint[16];
    u32 trackSectionTable;
} Arrangement;

typedef struct TrackEntry {
    u32 time;
    u8 programChange;
    u8 velocity;
    u8 reserved[2];
    u16 pattern;
    s8 transpose;
    s8 velocityAdd;
} TrackEntry;

typedef struct Track {
    TrackEntry *base;
    TrackEntry *address;
} Track;

typedef struct Note {
    struct Note *next;
    struct Note *previous;
    u32 id;
    s32 endTime;
    u8 section;
    u8 timeIndex;
    u8 reserved[2];
} Note;

typedef struct NoteData {
    u16 time;
    u8 key;
    u8 velocity;
    u16 length;
} NoteData;

typedef struct ProgramState {
    u16 macroId;
    u8 priority;
    u8 maxVoices;
} ProgramState;

typedef struct SequenceStream {
    u8 *nextAddress;
    u16 value;
    s16 nextDelta;
    u32 nextTime;
} SequenceStream;

typedef struct CurrentPattern {
    u32 lengthTime;
    u32 baseTime;
    NoteData *address;
    TrackEntry *patternInfo;
    SequenceStream pitchBend;
    SequenceStream modulation;
    u8 midiChannel;
} CurrentPattern;

typedef struct SequenceEvent {
    struct SequenceEvent *next;
    struct SequenceEvent *previous;
    u32 time;
    union {
        TrackEntry *trackAddress;
        struct {
            NoteData *address;
            CurrentPattern *base;
        } pattern;
    } info;
    u8 type;
    u8 trackId;
} SequenceEvent;

typedef struct MasterTrackData {
    volatile u32 time;
    u32 beatsPerMinute;
} MasterTrackData;

typedef struct MasterTrack {
    MasterTrackData *base;
    MasterTrackData *address;
} MasterTrack;

typedef struct Ticks {
    u32 low;
    s32 high;
} Ticks;

typedef struct SequenceSection {
    MasterTrack masterTrack;
    u32 beatsPerMinute;
    Ticks tickDelta[2];
    SequenceEvent *globalEventRoot;
    Ticks time[2];
    u8 timeIndex;
    u16 speed;
    u16 loopCount;
    u8 loopDisabled;
} SequenceSection;

typedef struct Crossfade {
    u32 firstSequenceId;
    u16 firstTime;
    u32 secondSequenceId;
    u16 secondTime;
    void *secondArrangement;
    u16 secondGroupId;
    u16 secondSongId;
    u8 secondVolume;
    u8 secondStudio;
    u32 secondTrackMute[2];
    u16 secondSpeed;
    u8 flags;
} Crossfade;

typedef struct SequenceInstance {
    struct SequenceInstance *next;
    struct SequenceInstance *previous;
    u8 state;
    u8 index;
    u16 groupId;
    u32 publicId;
    Page *normalPages;
    u8 normalTranslation[128];
    Page *drumPages;
    u8 drumTranslation[128];
    Arrangement *arrangement;
    u32 trackMute[2];
    Track tracks[64];
    u8 trackVolumeGroup[64];
    CurrentPattern patterns[64];
    Note *notesInUse[2];
    Note *keyOffNotes;
    ProgramState programState[16];
    u8 defaultVolumeGroup;
    Crossfade crossfade;
    u32 *synchronizedSequenceId;
    u8 synchronizeActive;
    u8 defaultStudio;
    u8 keyOffCheck;
    SequenceEvent events[64];
    u8 *trackSectionTable;
    SequenceSection sections[16];
} SequenceInstance;

extern Note *lbl_80347C6C;
extern SequenceInstance *lbl_80347C74;
extern SequenceInstance *lbl_80347C78;
extern SequenceInstance *lbl_80347C7C;
extern SequenceInstance lbl_8031ED08[];

extern void fn_80279EF4(u32 voiceId);

static inline u32 GetPrivateId(u32 sequenceId)
{
    u32 originalId = sequenceId;
    SequenceInstance *sequence;

    sequenceId &= 0x7FFFFFFF;
    for (sequence = lbl_80347C7C; sequence != 0; sequence = sequence->next) {
        if (sequence->publicId == sequenceId) {
            return sequence->index | (originalId & 0x80000000);
        }
    }
    for (sequence = lbl_80347C78; sequence != 0; sequence = sequence->next) {
        if (sequence->publicId == sequenceId) {
            return sequence->index | (originalId & 0x80000000);
        }
    }
    return 0xFFFFFFFF;
}

static inline void KillNotes(SequenceInstance *sequence)
{
    Note *note;
    u32 index;

    for (index = 0; index < 2; ++index) {
        for (note = sequence->notesInUse[index]; note != 0; note = note->next) {
            fn_80279EF4(note->id);
        }
    }
    for (note = sequence->keyOffNotes; note != 0; note = note->next) {
        fn_80279EF4(note->id);
    }
}

static inline void ResetNotes(SequenceInstance *sequence)
{
    Note *note;
    u32 index;

    for (index = 0; index < 2; ++index) {
        note = sequence->notesInUse[index];
        if (note != 0) {
            for (; note->next != 0; note = note->next) {
            }
            if (lbl_80347C6C != 0) {
                note->next = lbl_80347C6C;
                lbl_80347C6C->previous = note;
            }
            lbl_80347C6C = sequence->notesInUse[index];
            sequence->notesInUse[index] = 0;
        }
    }

    note = sequence->keyOffNotes;
    if (note != 0) {
        for (; note->next != 0; note = note->next) {
        }
        if (lbl_80347C6C != 0) {
            note->next = lbl_80347C6C;
            lbl_80347C6C->previous = note;
        }
        lbl_80347C6C = sequence->keyOffNotes;
        sequence->keyOffNotes = 0;
    }
}

#endif
