#include "musyx_synth_voice_full_types.h"

typedef signed char s8;
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned int bool;

typedef struct PlaybackInfo {
    u32 frequency;
    u8 stereo;
    u8 bits;
    s8 device_name[256];
    s8 version_text[256];
} PlaybackInfo;

typedef struct SynthInfo {
    u32 mix_frequency;
    u32 sample_count;
    PlaybackInfo playback;
    u8 voice_count;
    u8 maximum_music_voices;
    u8 maximum_effect_voices;
    u8 studio_count;
} SynthInfo;

extern SynthInfo lbl_8032B388;
extern MusyxSynthVoice *lbl_80347CB0;

extern u32 fn_802836C8(u32 voice_index);
extern void fn_802789E4(MusyxSynthVoice *voice);
extern u32 fn_80278D48(MusyxSynthVoice *voice, u32 is_master);
extern void fn_8027A230(MusyxSynthVoice *voice);
extern void fn_80282318(int channel, int set, int note);

u32 fn_8026A934(int key_wide, int channel_wide, int set_wide, u32 is_master, u32 *rejected)
{ u8 key = (u8)key_wide; u8 channel = (u8)channel_wide; u8 set = (u8)set_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 index;
    u32 voice_id;
    u32 internal_id;
    MusyxSynthVoice *voice;
    MusyxSynthVoice *last_voice;
    bool legato_voice_is_starting;

    legato_voice_is_starting = 0;
    voice_id = 0xffffffff;

    for (index = 0, voice = lbl_80347CB0;
         index < lbl_8032B388.voice_count;
         ++index, ++voice) {
        if (voice->prefix.blocked == 0 &&
            voice->prefix.voiceId != 0xffffffff &&
            voice->prefix.midiChannel == channel &&
            voice->prefix.midiSet == set) {
            if ((voice->prefix.controlFlags & 2) != 0) {
                legato_voice_is_starting = 1;
            }
            if ((voice->prefix.controlFlags & 0x10) != 0 &&
                (voice->prefix.controlFlags & 0x10000000008ULL) != 0x8 &&
                fn_802836C8(index)) {
                if (voice_id == 0xffffffff &&
                    (voice->prefix.controlFlags & 0x20002) == 0x20002) {
                    *rejected = 1;
                    return 0xffffffff;
                }
                last_voice = voice;
                voice->portamentoCurrentPitch =
                    (voice->currentNote * 65536) +
                    (voice->currentDetune * 65536) / 100;
                voice->lastNote = voice->currentNote;
                voice->currentNote =
                    key + ((voice->currentNote & 0xff) - voice->originalNote);
                voice->originalNote = key;
                voice->currentDetune = 0;
                voice->portamentoTime = 0;
                voice->prefix.controlFlags |= 0x20000;
                fn_802789E4(&lbl_80347CB0[index]);
                if (voice_id == 0xffffffff) {
                    voice->prefix.childVoiceId = 0xffffffff;
                    voice->prefix.parentVoiceId = 0xffffffff;
                    voice_id = fn_80278D48(&lbl_80347CB0[index], is_master);
                    internal_id = voice->prefix.voiceId;
                } else {
                    lbl_80347CB0[internal_id & 0xff].prefix.childVoiceId =
                        voice->prefix.voiceId;
                    voice->prefix.parentVoiceId = internal_id;
                    internal_id = voice->prefix.voiceId;
                    fn_80278D48(&lbl_80347CB0[index], 0);
                }
            }
        }
    }

    if (voice_id != 0xffffffff) {
        fn_8027A230(last_voice);
        fn_80282318(last_voice->prefix.midiChannel,
                    last_voice->prefix.midiSet,
                    last_voice->currentNote);
        *rejected = 0;
    } else {
        *rejected = legato_voice_is_starting;
    }
    return voice_id;
}
