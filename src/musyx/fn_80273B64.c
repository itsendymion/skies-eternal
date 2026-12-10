#include "musyx_synth_voice_types.h"

typedef struct MusyxMacroMainEntry {
    MusyxU16 count;
    MusyxU16 firstSubtable;
} MusyxMacroMainEntry;

extern MusyxMacroMainEntry lbl_80333E30[];
extern MusyxU16 lbl_80347D08;
extern MusyxU16 lbl_80347D0A;
extern MusyxU16 lbl_80347D0C;
extern MusyxU16 lbl_80347D0E;
extern MusyxU16 lbl_80347D10;
extern MusyxU16 lbl_80347D12;

extern void fn_80284268(MusyxU32 sampleBase,
                        MusyxU32 sampleLength);

void fn_80273B64(MusyxU32 sampleBase, MusyxU32 sampleLength)
{
    int index;

    lbl_80347D12 = 0;
    lbl_80347D10 = 0;
    lbl_80347D0E = 0;
    lbl_80347D0C = 0;
    lbl_80347D08 = 0;
    lbl_80347D0A = 0;
    for (index = 0; index < 512; ++index) {
        lbl_80333E30[index].count = 0;
        lbl_80333E30[index].firstSubtable = 0;
    }
    fn_80284268(sampleBase, sampleLength);
}
