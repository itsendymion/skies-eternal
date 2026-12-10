typedef unsigned char MusyxU8;
typedef signed int MusyxS32;
typedef unsigned int MusyxU32;
typedef unsigned short MusyxU16;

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

extern MusyxU8 fn_80282F7C(int controller);

void fn_8028216C(MusyxControllerDestination *destination,
                 int controller_wide,
                 MusyxS32 scale,
                 int combine_wide,
                 MusyxU32 isVariable)
{ MusyxU8 controller = (MusyxU8)controller_wide; MusyxU8 combine = (MusyxU8)combine_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU8 index;

    if (combine == 0) {
        destination->sourceCount = 0;
    }

    if (destination->sourceCount < 4) {
        index = destination->sourceCount++;
        if (isVariable == 0) {
            controller = fn_80282F7C(controller);
        } else {
            combine |= 0x10;
        }

        destination->source[index].midiController =
            controller;
        destination->source[index].combine = combine;
        destination->source[index].scale = scale;
    }
}
