typedef unsigned char u8;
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

int fn_8026D488(int volumeGroup_wide)
{ u8 volumeGroup = (u8)volumeGroup_wide; /* skies: narrowed on entry, as on PowerPC */
    if (lbl_8032B59C[volumeGroup].type != 4 &&
        (lbl_80347CA8 & (1 << volumeGroup)) != 0 &&
        lbl_8032B59C[volumeGroup].start > lbl_8032B59C[volumeGroup].target) {
        return 1;
    }
    return 0;
}
