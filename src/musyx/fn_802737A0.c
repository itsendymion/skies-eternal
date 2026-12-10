#include "musyx_synth_voice_types.h"

typedef struct MusyxMacroMainEntry {
    MusyxU16 count;
    MusyxU16 firstSubtable;
} MusyxMacroMainEntry;

typedef struct MusyxMacroSubtableEntry {
    void *data;
    MusyxU16 id;
    MusyxU16 referenceCount;
} MusyxMacroSubtableEntry;

extern MusyxMacroMainEntry lbl_80333E30[512];
extern MusyxMacroSubtableEntry lbl_80334630[2048];
extern MusyxMacroSubtableEntry lbl_80347CF8;
extern MusyxMacroSubtableEntry *lbl_80347CF4;
extern MusyxS32 lbl_80347D00;
extern MusyxS32 lbl_80347D04;

extern MusyxS32 fn_80273790(void *first, void *second);
extern void *fn_80283374(void *key, void *base,
                         MusyxU16 count, MusyxU32 size,
                         MusyxS32 (*compare)(void *, void *));

void *fn_802737A0(int macroId_wide)
{ MusyxU16 macroId = (MusyxU16)macroId_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 baseIndex;
    MusyxMacroSubtableEntry *result;

    lbl_80347D00 = macroId >> 6;

    if (lbl_80333E30[macroId >> 6].count != 0) {
        baseIndex =
            lbl_80333E30[macroId >> 6].firstSubtable;
        lbl_80347D04 = baseIndex;
        lbl_80347CF8.id = macroId;
        result =
                 fn_80283374(
                     &lbl_80347CF8,
                     &lbl_80334630[baseIndex],
                     lbl_80333E30[macroId >> 6].count,
                     sizeof(MusyxMacroSubtableEntry),
                     fn_80273790);
        lbl_80347CF4 = result;
        if (result != 0) {
            return result->data;
        }
    }

    return 0;
}
