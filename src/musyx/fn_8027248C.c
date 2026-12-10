#include "musyx_synth_voice_types.h"

typedef struct MusyxLayerEntry {
    void *data;
    MusyxU16 id;
    MusyxU16 count;
    MusyxU16 referenceCount;
} MusyxLayerEntry;

extern MusyxLayerEntry lbl_8032E830[256];
extern MusyxU16 lbl_80347D0C;

extern void fn_80285544(void);
extern void fn_8028550C(void);

MusyxU32 fn_8027248C(int id_wide)
{ MusyxU16 id = (MusyxU16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 index;
    MusyxS32 moveIndex;

    fn_80285544();
    for (index = 0;
         index < lbl_80347D0C &&
         lbl_8032E830[index].id != id;
         ++index) {
    }

    if (index != lbl_80347D0C &&
        --lbl_8032E830[index].referenceCount == 0) {
        for (moveIndex = index + 1;
             moveIndex < lbl_80347D0C; ++moveIndex) {
            lbl_8032E830[moveIndex - 1] =
                lbl_8032E830[moveIndex];
        }

        --lbl_80347D0C;
        fn_8028550C();
        return 1;
    }

    fn_8028550C();
    return 0;
}
