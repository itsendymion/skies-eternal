#include "musyx_synth_voice_full_types.h"

struct MusyxVidList {
    MusyxVidList *next;
    MusyxVidList *previous;
    MusyxU32 voiceId;
    MusyxU32 root;
};

MusyxU32 fn_80278D34(MusyxSynthVoice *voice) {
    voice->prefix.voiceIdMasterList = voice->prefix.voiceIdList;
    return voice->prefix.voiceIdList->voiceId;
}
