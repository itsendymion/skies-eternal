#include "musyx_synth_voice_types.h"

typedef struct MusyxDataEntry {
    void *data;
    MusyxU16 id;
    MusyxU16 referenceCount;
} MusyxDataEntry;

extern MusyxDataEntry lbl_8032F430[2048];
extern MusyxU16 lbl_80347D10;

extern void fn_80285544(void);
extern void fn_8028550C(void);

MusyxU32 fn_80272854(int id_wide)
{ MusyxU16 id = (MusyxU16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 index;
    MusyxS32 moveIndex;

    fn_80285544();
    for (index = 0;
         index < lbl_80347D10 &&
         lbl_8032F430[index].id != id;
         ++index) {
    }

    if (index != lbl_80347D10 &&
        --lbl_8032F430[index].referenceCount == 0) {
        for (moveIndex = index + 1;
             moveIndex < lbl_80347D10; ++moveIndex) {
            lbl_8032F430[moveIndex - 1] =
                lbl_8032F430[moveIndex];
        }

        --lbl_80347D10;
        fn_8028550C();
        return 1;
    }

    fn_8028550C();
    return 0;
}
