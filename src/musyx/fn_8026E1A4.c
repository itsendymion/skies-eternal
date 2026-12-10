#include "musyx_synth_voice_full_types.h"

struct MusyxVidList {
    struct MusyxVidList *next;
    struct MusyxVidList *previous;
    MusyxU32 publicId;
    MusyxU32 rootVoiceId;
};

typedef struct PlaybackInfo {
    MusyxU32 frequency;
    MusyxU8 stereo;
    MusyxU8 bits;
    MusyxS8 deviceName[256];
    MusyxS8 versionText[256];
} PlaybackInfo;

typedef struct SynthInfo {
    MusyxU32 mixFrequency;
    MusyxU32 sampleCount;
    PlaybackInfo playback;
    MusyxU8 voiceCount;
    MusyxU8 maximumMusicVoices;
    MusyxU8 maximumEffectVoices;
    MusyxU8 studioCount;
} SynthInfo;

typedef void (*MusyxAuxCallback)(void);

extern SynthInfo lbl_8032B388;
extern MusyxSynthVoice *lbl_80347CB0;
extern MusyxAuxCallback lbl_8032BD7C[];
extern MusyxAuxCallback lbl_8032BDBC[];
extern MusyxU8 lbl_80347C9C[8];
extern MusyxU8 lbl_80347C8C[8];

extern void fn_80279EF4(MusyxU32 publicId);
extern MusyxU32 fn_802836C8(MusyxU32 voice);
extern void fn_80283F74(MusyxU32 voice);
extern void fn_80285544(void);
extern void fn_8028550C(void);
extern void fn_80283FE8(MusyxU8 studio);

void fn_8026E1A4(int studio_wide)
{ MusyxU8 studio = (MusyxU8)studio_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU32 index;

    for (index = 0; index < lbl_8032B388.voiceCount; ++index) {
        if (studio == lbl_80347CB0[index].prefix.studio) {
            if (lbl_80347CB0[index].prefix.voiceId != 0xFFFFFFFF) {
                fn_80279EF4(
                    lbl_80347CB0[index].prefix.voiceIdList->publicId);
            } else if (fn_802836C8(index)) {
                fn_80283F74(index);
            }
        }
    }

    fn_80285544();
    lbl_8032BD7C[studio] = 0;
    lbl_8032BDBC[studio] = 0;
    lbl_80347C9C[studio] = 0xFF;
    lbl_80347C8C[studio] = 0xFF;
    fn_8028550C();
    fn_80283FE8(studio);
}
