#include "musyx_synth_voice_types.h"

struct MusyxVidList {
    struct MusyxVidList *next;
    struct MusyxVidList *previous;
    MusyxU32 publicId;
    MusyxU32 rootVoiceId;
};

extern MusyxVidList *lbl_80347D38;
extern MusyxVidList *lbl_80347D3C;
extern MusyxU32 lbl_80347D40;

static inline MusyxU32 get_new_public_id(void)
{
    MusyxU32 publicId;

    do {
        publicId = lbl_80347D40++;
    } while (publicId == 0xFFFFFFFF);
    return publicId;
}

MusyxU32 fn_80278D48(MusyxSynthVoicePrefix *voice, MusyxU32 isMaster)
{
    MusyxU32 publicId;
    MusyxVidList *next;
    MusyxVidList *previous;
    MusyxVidList *entry;
    MusyxVidList *freeHead;

    publicId = get_new_public_id();
    previous = 0;
    next = lbl_80347D3C;

    while (next != 0) {
        if (next->publicId > publicId) {
            break;
        }
        if (next->publicId == publicId) {
            publicId = get_new_public_id();
        }
        previous = next;
        next = next->next;
    }

    freeHead = lbl_80347D38;
    entry = freeHead;
    if (freeHead == 0) {
        return 0xFFFFFFFF;
    }
    if ((lbl_80347D38 = entry->next) != 0) {
        lbl_80347D38->previous = 0;
    }
    if (previous == 0) {
        lbl_80347D3C = entry;
    } else {
        previous->next = entry;
    }
    entry->previous = previous;
    entry->next = next;
    if (next != 0) {
        next->previous = entry;
    }
    entry->publicId = publicId;
    entry->rootVoiceId = voice->voiceId;
    voice->voiceIdMasterList = isMaster ? entry : 0;
    voice->voiceIdList = entry;
    if (isMaster != 0) {
        return publicId;
    }
    return voice->voiceId;
}

static inline MusyxVidList *get_public_id_entry(MusyxU32 publicId)
{
    MusyxVidList *entry = lbl_80347D3C;

    while (entry != 0) {
        if (entry->publicId == publicId) {
            return entry;
        }
        if (entry->publicId > publicId) {
            break;
        }
        entry = entry->next;
    }
    return 0;
}

MusyxU32 fn_80278E4C(MusyxU32 publicId)
{
    MusyxVidList *entry;

    if (publicId != 0xFFFFFFFF) {
        if ((entry = get_public_id_entry(publicId)) != 0) {
            return entry->rootVoiceId;
        }
    }
    return 0xFFFFFFFF;
}
