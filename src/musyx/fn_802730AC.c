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

extern MusyxFxGroup lbl_80333A30[128];
extern MusyxU16 lbl_80347D08;

extern void fn_80285544(void);
extern void fn_8028550C(void);

MusyxU32 fn_802730AC(int groupId_wide)
{ MusyxU16 groupId = (MusyxU16)groupId_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 index;
    MusyxS32 moveIndex;

    for (index = 0;
         index < lbl_80347D08 &&
         groupId != lbl_80333A30[index].id;
         ++index) {
    }

    if (index != lbl_80347D08) {
        fn_80285544();
        for (moveIndex = index + 1;
             moveIndex < lbl_80347D08; ++moveIndex) {
            lbl_80333A30[moveIndex - 1] =
                lbl_80333A30[moveIndex];
        }

        --lbl_80347D08;
        fn_8028550C();
        return 1;
    }
    return 0;
}
