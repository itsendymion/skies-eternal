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

MusyxU32 fn_80272244(int id_wide, void *data,
                     int count_wide)
{ MusyxU16 id = (MusyxU16)id_wide; MusyxU16 count = (MusyxU16)count_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 index;
    MusyxS32 moveIndex;

    fn_80285544();

    for (index = 0;
         index < lbl_80347D0C &&
         lbl_8032E830[index].id < id;
         ++index) {
    }

    if (index < lbl_80347D0C) {
        if (id != lbl_8032E830[index].id) {
            if (lbl_80347D0C < 256) {
                for (moveIndex = lbl_80347D0C - 1;
                     moveIndex >= index; --moveIndex) {
                    lbl_8032E830[moveIndex + 1] =
                        lbl_8032E830[moveIndex];
                }
                ++lbl_80347D0C;
            } else {
                fn_8028550C();
                return 0;
            }
        } else {
            ++lbl_8032E830[index].referenceCount;
            fn_8028550C();
            return 0;
        }
    } else if (lbl_80347D0C < 256) {
        ++lbl_80347D0C;
    } else {
        fn_8028550C();
        return 0;
    }

    lbl_8032E830[index].id = id;
    lbl_8032E830[index].data = data;
    lbl_8032E830[index].count = count;
    lbl_8032E830[index].referenceCount = 1;
    fn_8028550C();
    return 1;
}
