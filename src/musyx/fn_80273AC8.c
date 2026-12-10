#include "musyx_synth_voice_types.h"

typedef struct MusyxFxEntry {
    MusyxU16 id;
    MusyxU16 macro;
    MusyxU8 maxVoices;
    MusyxU8 priority;
    MusyxU8 volume;
    MusyxU8 panning;
    MusyxU8 key;
    MusyxU8 voiceGroup;
} MusyxFxEntry;

typedef struct MusyxFxGroup {
    MusyxU16 id;
    MusyxU16 effectCount;
    MusyxFxEntry *effects;
} MusyxFxGroup;

extern MusyxFxEntry lbl_8033865C;
extern MusyxFxGroup lbl_80333A30[128];
extern MusyxU16 lbl_80347D08;

extern MusyxS32 fn_80273AB8(void *first, void *second);
extern void *fn_80283374(void *key, void *base,
                         MusyxU16 count, MusyxU32 size,
                         MusyxS32 (*compare)(void *, void *));

MusyxFxEntry *fn_80273AC8(int effectId_wide)
{ MusyxU16 effectId = (MusyxU16)effectId_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxFxEntry *effect;
    MusyxS32 index;

    lbl_8033865C.id = effectId;
    for (index = 0; index < lbl_80347D08; ++index) {
        if ((effect =
                 fn_80283374(&lbl_8033865C,
                             lbl_80333A30[index].effects,
                             lbl_80333A30[index].effectCount,
                             sizeof(MusyxFxEntry),
                             fn_80273AB8)) != 0) {
            return effect;
        }
    }

    return 0;
}
