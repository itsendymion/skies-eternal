#include "musyx_synth_voice_types.h"

typedef struct MusyxMacroMainEntry {
    MusyxU16 count;
    MusyxU16 first;
} MusyxMacroMainEntry;

typedef struct MusyxMacroEntry {
    void *data;
    MusyxU16 id;
    MusyxU16 referenceCount;
} MusyxMacroEntry;

extern MusyxMacroMainEntry lbl_80333E30[512];
extern MusyxMacroEntry lbl_80334630[2048];
extern MusyxU16 lbl_80347D0A;

extern void fn_80285544(void);
extern void fn_8028550C(void);

MusyxU32 fn_80273208(int macroId_wide,
                     void *macroData)
{ MusyxU16 macroId = (MusyxU16)macroId_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 mainIndex;
    MusyxS32 position;
    MusyxS32 base;
    MusyxS32 index;

    fn_80285544();

    mainIndex = (macroId >> 6) & 0x3FF;

    if (lbl_80333E30[mainIndex].count == 0) {
        position = base =
            lbl_80333E30[mainIndex].first =
                lbl_80347D0A;
    } else {
        base = lbl_80333E30[mainIndex].first;
        for (index = 0;
             index < lbl_80333E30[mainIndex].count &&
             lbl_80334630[base + index].id < macroId;
             ++index) {
        }

        if (index < lbl_80333E30[mainIndex].count) {
            position = base + index;
            if (macroId ==
                lbl_80334630[position].id) {
                ++lbl_80334630[position].referenceCount;
                fn_8028550C();
                return 0;
            }
        } else {
            position = base + index;
        }
    }

    if (lbl_80347D0A < 2048) {
        for (index = 0; index < 512; ++index) {
            if (lbl_80333E30[index].first > base) {
                ++lbl_80333E30[index].first;
            }
        }

        index = lbl_80347D0A - 1;
        for (; index >= position; --index) {
            lbl_80334630[index + 1] =
                lbl_80334630[index];
        }

        lbl_80334630[position].id = macroId;
        lbl_80334630[position].data = macroData;
        lbl_80334630[position].referenceCount = 1;
        ++lbl_80333E30[mainIndex].count;
        ++lbl_80347D0A;
        fn_8028550C();
        return 1;
    }
    fn_8028550C();
    return 0;
}
