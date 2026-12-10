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

MusyxU32 fn_80272650(int id_wide, void *data)
{ MusyxU16 id = (MusyxU16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 index;
    MusyxS32 moveIndex;

    fn_80285544();

    for (index = 0;
         index < lbl_80347D10 &&
         lbl_8032F430[index].id < id;
         ++index) {
    }

    if (index < lbl_80347D10) {
        if (id != lbl_8032F430[index].id) {
            if (lbl_80347D10 < 2048) {
                for (moveIndex = lbl_80347D10 - 1;
                     moveIndex >= index; --moveIndex) {
                    lbl_8032F430[moveIndex + 1] =
                        lbl_8032F430[moveIndex];
                }
                ++lbl_80347D10;
            } else {
                fn_8028550C();
                return 0;
            }
        } else {
            fn_8028550C();
            ++lbl_8032F430[index].referenceCount;
            return 0;
        }
    } else if (lbl_80347D10 < 2048) {
        ++lbl_80347D10;
    } else {
        fn_8028550C();
        return 0;
    }

    lbl_8032F430[index].id = id;
    lbl_8032F430[index].data = data;
    lbl_8032F430[index].referenceCount = 1;
    fn_8028550C();
    return 1;
}
