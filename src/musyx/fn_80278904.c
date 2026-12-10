#include "musyx_synth_voice_types.h"

struct MusyxVidList {
    MusyxVidList *next;
    MusyxVidList *previous;
    MusyxU32 publicId;
    MusyxU32 rootVoiceId;
};

extern MusyxVidList lbl_80338688[];
extern MusyxVidList *lbl_80347D38;
extern MusyxVidList *lbl_80347D3C;
extern MusyxU32 lbl_80347D40;

void fn_80278904(void)
{
    int index;
    MusyxVidList *previous;

    lbl_80347D40 = 0;
    lbl_80347D3C = 0;
    lbl_80347D38 = lbl_80338688;

    for (previous = 0, index = 0;
         index < 128;
         previous = &lbl_80338688[index], ++index) {
        lbl_80338688[index].previous = previous;
        if (previous != 0) {
            previous->next = &lbl_80338688[index];
        }
    }

    previous->next = 0;
}
