#include "musyx_sequence_types.h"

typedef struct SequenceVolumeDefinition {
    u8 track;
    u8 volumeGroup;
} SequenceVolumeDefinition;

typedef struct SequencePlayParameters {
    u32 flags;
    u32 trackMute[2];
    u16 speed;
    struct {
        u16 time;
        u8 target;
    } volume;
    u8 numSequenceVolumeDefinitions;
    SequenceVolumeDefinition *sequenceVolumeDefinitions;
    u8 numFaded;
    u8 *faded;
} SequencePlayParameters;

extern void fn_8026CF58(int volume, int time, int volumeGroup, int mode,
                        u32 sequenceId);
extern void fn_8026DCE4(int volume, int time, u32 sequenceId, int mode);
extern void fn_8026DC54(u32 sequenceId);
extern void fn_8026DC8C(u32 sequenceId, u32 firstMask, u32 secondMask);
extern void fn_8026DC0C(u32 sequenceId, u16 speed);
extern u32 fn_8027BDC0(int groupId, int songId, void *song,
                       void *parameters, int noInterrupt, int studio);
extern u32 fn_8027BF0C(int groupId, int songId, void *song,
                       void *parameters, int studio);

static inline void SequenceSpeed(u32 sequenceId, int speed_wide)
{ u16 speed = (u16)speed_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 section;

    sequenceId = GetPrivateId(sequenceId);
    if ((sequenceId & 0x80000000) == 0) {
        for (section = 0; section < 16; ++section) {
            lbl_8031ED08[sequenceId].sections[section].speed = speed;
        }
    } else {
        sequenceId &= ~0x80000000;
        lbl_8031ED08[sequenceId].crossfade.flags |= 0x20;
        lbl_8031ED08[sequenceId].crossfade.secondSpeed = speed;
    }
}

static inline void ContinueSequence(u32 sequenceId)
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

static inline void MuteSequence(u32 sequenceId, u32 firstMask,
                                u32 secondMask)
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

static inline void SetSequenceVolume(int volume_wide, int time_wide, u32 sequenceId,
                                     int mode_wide)
{ u8 volume = (u8)volume_wide; u16 time = (u16)time_wide; u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 index;
    u32 publicId;

    publicId = sequenceId;
    sequenceId = GetPrivateId(sequenceId);
    if (sequenceId == 0xFFFFFFFF) {
        return;
    }

    if ((sequenceId & 0x80000000) == 0) {
        fn_8026CF58(volume, time,
                    lbl_8031ED08[sequenceId].defaultVolumeGroup, mode,
                    publicId);
        for (index = 0; index < 64; ++index) {
            if (lbl_8031ED08[sequenceId].trackVolumeGroup[index] !=
                lbl_8031ED08[sequenceId].defaultVolumeGroup) {
                fn_8026CF58(
                    volume, time,
                    lbl_8031ED08[sequenceId].trackVolumeGroup[index], 0,
                    0xFFFFFFFF);
            }
        }
    } else {
        sequenceId &= ~0x80000000;
        switch (mode & 0xF) {
        case 0:
            lbl_8031ED08[sequenceId].crossfade.secondVolume = volume;
            break;
        case 1:
            lbl_8031ED08[sequenceId].synchronizedSequenceId = 0;
            break;
        case 2:
            lbl_8031ED08[sequenceId].crossfade.flags |= 8;
            lbl_8031ED08[sequenceId].crossfade.secondVolume = volume;
            break;
        case 3:
            lbl_8031ED08[sequenceId].crossfade.flags |= 0x80;
            lbl_8031ED08[sequenceId].crossfade.secondVolume = volume;
            break;
        }
    }
}

void fn_80267E94(Crossfade *crossfade, u32 *newSequenceId, int interruptCall_wide)
{ u8 interruptCall = (u8)interruptCall_wide; /* skies: narrowed on entry, as on PowerPC */
    SequencePlayParameters parameters;
    u32 sequenceId;
    u16 time;

    sequenceId = GetPrivateId(crossfade->firstSequenceId);

    if ((crossfade->flags & 4) != 0) {
        lbl_8031ED08[sequenceId].crossfade = *crossfade;
        lbl_8031ED08[sequenceId].synchronizeActive = 1;
        lbl_8031ED08[sequenceId].synchronizedSequenceId = newSequenceId;
        lbl_8031ED08[sequenceId].crossfade.flags &= ~4;
        *newSequenceId = crossfade->firstSequenceId | 0x80000000;
        return;
    }

    if (interruptCall) {
        time = crossfade->firstTime < 5 ? 5 : crossfade->firstTime;
        if ((crossfade->flags & 1) != 0) {
            SetSequenceVolume(0, time, crossfade->firstSequenceId, 2);
        } else if ((crossfade->flags & 0x40) != 0) {
            SetSequenceVolume(0, time, crossfade->firstSequenceId, 3);
        } else {
            SetSequenceVolume(0, time, crossfade->firstSequenceId, 1);
        }
    } else {
        if ((crossfade->flags & 1) != 0) {
            fn_8026DCE4(0, crossfade->firstTime, crossfade->firstSequenceId, 2);
        } else if ((crossfade->flags & 0x40) != 0) {
            fn_8026DCE4(0, crossfade->firstTime, crossfade->firstSequenceId, 3);
        } else {
            fn_8026DCE4(0, crossfade->firstTime, crossfade->firstSequenceId, 1);
        }
    }

    if (newSequenceId == 0) {
        return;
    }

    if ((crossfade->flags & 2) != 0) {
        if (GetPrivateId(crossfade->secondSequenceId) != 0xFFFFFFFF) {
            if (interruptCall) {
                ContinueSequence(crossfade->secondSequenceId);
                SetSequenceVolume(crossfade->secondVolume,
                                  crossfade->secondTime,
                                  crossfade->secondSequenceId, 0);
                if ((crossfade->flags & 0x10) != 0) {
                    MuteSequence(crossfade->secondSequenceId,
                                 crossfade->secondTrackMute[0],
                                 crossfade->secondTrackMute[1]);
                }
                if ((crossfade->flags & 0x20) != 0) {
                    SequenceSpeed(crossfade->secondSequenceId,
                                  crossfade->secondSpeed);
                }
            } else {
                fn_8026DC54(crossfade->secondSequenceId);
                fn_8026DCE4(crossfade->secondVolume, crossfade->secondTime,
                            crossfade->secondSequenceId, 0);
                if ((crossfade->flags & 0x10) != 0) {
                    fn_8026DC8C(crossfade->secondSequenceId,
                                crossfade->secondTrackMute[0],
                                crossfade->secondTrackMute[1]);
                }
                if ((crossfade->flags & 0x20) != 0) {
                    fn_8026DC0C(crossfade->secondSequenceId,
                                crossfade->secondSpeed);
                }
            }
            *newSequenceId = crossfade->secondSequenceId;
        } else {
            *newSequenceId = 0xFFFFFFFF;
        }
    } else {
        parameters.flags = 4;
        if ((crossfade->flags & 8) != 0) {
            parameters.flags |= 0x10;
        }
        if ((crossfade->flags & 0x20) != 0) {
            parameters.flags |= 2;
            parameters.speed = crossfade->secondSpeed;
        }
        if ((crossfade->flags & 0x10) != 0) {
            parameters.flags |= 1;
            parameters.trackMute[0] = crossfade->secondTrackMute[0];
            parameters.trackMute[1] = crossfade->secondTrackMute[1];
        }
        parameters.volume.time = crossfade->secondTime;
        parameters.volume.target = crossfade->secondVolume;
        parameters.numFaded = 0;
        if (interruptCall != 0) {
            if ((*newSequenceId = fn_8027BDC0(
                     crossfade->secondGroupId, crossfade->secondSongId,
                     crossfade->secondArrangement, &parameters, 1,
                     crossfade->secondStudio)) != 0xFFFFFFFF &&
                (crossfade->flags & 0x80) != 0) {
                MuteSequence(*newSequenceId, 0, 0);
            }
        } else {
            if ((*newSequenceId = fn_8027BF0C(
                     crossfade->secondGroupId, crossfade->secondSongId,
                     crossfade->secondArrangement, &parameters,
                     crossfade->secondStudio)) != 0xFFFFFFFF &&
                (crossfade->flags & 0x80) != 0) {
                fn_8026DC8C(*newSequenceId, 0, 0);
            }
        }
    }
}
