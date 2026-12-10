typedef unsigned char MusyxU8;
typedef unsigned short MusyxU16;
typedef signed int MusyxS32;
typedef unsigned int MusyxU32;

typedef struct MusyxControllerSource {
    MusyxU8 midiController;
    MusyxU8 combine;
    MusyxS32 scale;
} MusyxControllerSource;

typedef struct MusyxControllerDestination {
    MusyxControllerSource source[4];
    MusyxU16 oldValue;
    MusyxU8 sourceCount;
} MusyxControllerDestination;

extern MusyxControllerDestination lbl_8032C2AC[][4];
extern MusyxU32 lbl_8033BA78[][16];

extern MusyxU16 fn_80282390(void *voice,
                           MusyxControllerDestination *destination,
                           int channel,
                           int set);

MusyxU32 lbl_802FDB00[4] = {
    0x80000001,
    0x80000002,
    0x80000004,
    0x80000008
};

static inline MusyxU32 resetGlobalDirtyFlag(int channel_wide,
                                             int set_wide,
                                             MusyxU32 flag)
{ MusyxU8 channel = (MusyxU8)channel_wide; MusyxU8 set = (MusyxU8)set_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU32 result;

    if ((result = (flag & lbl_8033BA78[set][channel]) != 0) != 0) {
        lbl_8033BA78[set][channel] &= ~flag;
    }
    return result;
}

static inline MusyxU16 getGlobalInputValue(
    MusyxControllerDestination *destination,
    MusyxU32 dirtyMask,
    int channel_wide,
    int set_wide)
{ MusyxU8 channel = (MusyxU8)channel_wide; MusyxU8 set = (MusyxU8)set_wide; /* skies: narrowed on entry, as on PowerPC */
    if (!resetGlobalDirtyFlag(channel, set, dirtyMask)) {
        return destination->oldValue;
    }
    return fn_80282390(0, destination, channel, set);
}

MusyxU16 fn_80282B90(int studio_wide,
                     int index_wide,
                     int channel_wide,
                     int set_wide)
{ MusyxU8 studio = (MusyxU8)studio_wide; MusyxU8 index = (MusyxU8)index_wide; MusyxU8 channel = (MusyxU8)channel_wide; MusyxU8 set = (MusyxU8)set_wide; /* skies: narrowed on entry, as on PowerPC */
    return getGlobalInputValue(&lbl_8032C2AC[studio][index],
                               lbl_802FDB00[index],
                               channel,
                               set);
}
