#include "musyx_synth_voice_types.h"

typedef struct MusyxDataEntry {
    void *data;
    MusyxU16 id;
    MusyxU16 referenceCount;
} MusyxDataEntry;

extern MusyxDataEntry lbl_8032E030[256];
extern MusyxU16 lbl_80347D0E;

extern void fn_80285544(void);
extern void fn_8028550C(void);

MusyxU32 fn_802720C8(int id_wide)
{ MusyxU16 id = (MusyxU16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 index;
    MusyxS32 moveIndex;

    fn_80285544();
    for (index = 0;
         index < lbl_80347D0E &&
         lbl_8032E030[index].id != id;
         ++index) {
    }

    if (index != lbl_80347D0E &&
        --lbl_8032E030[index].referenceCount == 0) {
        for (moveIndex = index + 1;
             moveIndex < lbl_80347D0E; ++moveIndex) {
            lbl_8032E030[moveIndex - 1] =
                lbl_8032E030[moveIndex];
        }

        --lbl_80347D0E;
        fn_8028550C();
        return 1;
    }

    fn_8028550C();
    return 0;
}
