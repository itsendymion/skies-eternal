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

MusyxU32 fn_8027350C(int macroId_wide)
{ MusyxU16 macroId = (MusyxU16)macroId_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 mainIndex;
    MusyxS32 base;
    MusyxS32 index;

    fn_80285544();
    mainIndex = (macroId >> 6) & 0x3FFF;

    if (lbl_80333E30[mainIndex].count != 0) {
        base = lbl_80333E30[mainIndex].first;
        for (index = 0;
             index < lbl_80333E30[mainIndex].count &&
             macroId !=
                 lbl_80334630[base + index].id;
             ++index) {
        }

        if (index < lbl_80333E30[mainIndex].count) {
            if (--lbl_80334630[base + index]
                      .referenceCount == 0) {
                for (index = base + index + 1;
                     index < lbl_80347D0A; ++index) {
                    lbl_80334630[index - 1] =
                        lbl_80334630[index];
                }

                for (index = 0; index < 512; ++index) {
                    if (lbl_80333E30[index].first > base) {
                        --lbl_80333E30[index].first;
                    }
                }

                --lbl_80333E30[mainIndex].count;
                --lbl_80347D0A;
            }
        }
    }

    fn_8028550C();
    return 0;
}
