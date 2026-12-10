/* MusyX master-volume fader control adapted to retail symbol identities. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct MasterFader {
    float volume;
    float target;
    float start;
    float time;
    float deltaTime;
    float pauseVolume;
    float pauseTarget;
    float pauseStart;
    float pauseTime;
    float pauseDeltaTime;
    u32 sequenceId;
    u8 sequenceMode;
    u8 type;
} MasterFader;

extern MasterFader lbl_8032B59C[];
extern u32 lbl_80347CA8;

extern void fn_80283418(u32 *time);
extern void fn_80267684(u32 sequenceId);
extern void fn_80267408(u32 sequenceId);
extern void fn_80267C0C(u32 sequenceId, u32 firstMask, u32 secondMask);

static inline void handle_fader_termination(MasterFader *fader)
{
    switch (fader->sequenceMode) {
    case 1:
        fn_80267684(fader->sequenceId);
        break;
    case 2:
        fn_80267408(fader->sequenceId);
        break;
    case 3:
        fn_80267C0C(fader->sequenceId, 0, 0);
        break;
    }
}

static inline void setup_fader(MasterFader *fader, int volume_wide, u32 time,
                               int sequenceMode_wide, u32 sequenceId)
{ u8 volume = (u8)volume_wide; u8 sequenceMode = (u8)sequenceMode_wide; /* skies: narrowed on entry, as on PowerPC */
    fader->sequenceMode = sequenceMode;
    fader->sequenceId = sequenceId;
    if (time != 0) {
        fader->start = fader->volume;
        fader->target = (float)volume * (1.0f / 127.0f);
        fader->time = 1.0f;
        fader->deltaTime = 1280.0f / (float)time;
    } else {
        fader->volume = fader->target =
            (float)volume * (1.0f / 127.0f);
        if (fader->sequenceId != 0xFFFFFFFF) {
            handle_fader_termination(fader);
        }
    }
}

void fn_8026CF58(int volume_wide, int time_wide, int volumeGroup_wide, int sequenceMode_wide,
                 u32 sequenceId)
{ u8 volume = (u8)volume_wide; u16 time = (u16)time_wide; u8 volumeGroup = (u8)volumeGroup_wide; u8 sequenceMode = (u8)sequenceMode_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 convertedTime;
    u32 i;
    u8 type;
    MasterFader *fader;

    if ((convertedTime = time) != 0) {
        fn_80283418(&convertedTime);
    }

    switch (volumeGroup) {
    case 0xFF:
        for (fader = lbl_8032B59C, i = 0; i < 32; ++i, ++fader) {
            if (fader->type == 0 || fader->type == 1) {
                setup_fader(fader, volume, convertedTime, sequenceMode,
                            0xFFFFFFFF);
                lbl_80347CA8 |= 1 << i;
            }
        }
        return;

    case 0xFC:
        for (fader = lbl_8032B59C, i = 0; i < 32; ++i, ++fader) {
            if (fader->type == 2 || fader->type == 3) {
                setup_fader(fader, volume, convertedTime, sequenceMode,
                            0xFFFFFFFF);
                lbl_80347CA8 |= 1 << i;
            }
        }
        return;

    case 0xFA:
        type = 2;
        goto setup_type;
    case 0xFB:
        type = 3;
        goto setup_type;
    case 0xFD:
        type = 0;
        goto setup_type;
    case 0xFE:
        type = 1;
        goto setup_type;

    setup_type:
        for (fader = lbl_8032B59C, i = 0; i < 32; ++i, ++fader) {
            if (fader->type == type) {
                setup_fader(fader, volume, convertedTime, sequenceMode,
                            0xFFFFFFFF);
                lbl_80347CA8 |= 1 << i;
            }
        }
        return;

    default:
        setup_fader(&lbl_8032B59C[volumeGroup], volume, convertedTime,
                    sequenceMode, sequenceId);
        lbl_80347CA8 |= 1 << volumeGroup;
        return;
    }
}
