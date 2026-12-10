#define SND_FILTER int

#define synthInit fn_8026D5D4

/* skies: function selection keeps only fn_8026D5D4 (tools/port/transforms.py) */
#undef synthCheckFXRealloc
#define synthCheckFXRealloc skies_fn_8026D5D4_synthCheckFXRealloc
#undef synthExit
#define synthExit skies_fn_8026D5D4_synthExit
#undef synthFXCloneMidiSetup
#define synthFXCloneMidiSetup skies_fn_8026D5D4_synthFXCloneMidiSetup
#undef synthFXGetMaxVoices
#define synthFXGetMaxVoices skies_fn_8026D5D4_synthFXGetMaxVoices
#undef synthFXSetCtrl
#define synthFXSetCtrl skies_fn_8026D5D4_synthFXSetCtrl
#undef synthFXSetCtrl14
#define synthFXSetCtrl14 skies_fn_8026D5D4_synthFXSetCtrl14
#undef synthFXStart
#define synthFXStart skies_fn_8026D5D4_synthFXStart
#undef synthForceLowPrecisionUpdate
#define synthForceLowPrecisionUpdate skies_fn_8026D5D4_synthForceLowPrecisionUpdate
#undef synthGetTicksPerSecond
#define synthGetTicksPerSecond skies_fn_8026D5D4_synthGetTicksPerSecond
#undef synthGetVolume
#define synthGetVolume skies_fn_8026D5D4_synthGetVolume
#undef synthHandle
#define synthHandle skies_fn_8026D5D4_synthHandle
#undef synthInitPortamento
#define synthInitPortamento skies_fn_8026D5D4_synthInitPortamento
#undef synthIsFadeOutActive
#define synthIsFadeOutActive skies_fn_8026D5D4_synthIsFadeOutActive
#undef synthKeyStateUpdate
#define synthKeyStateUpdate skies_fn_8026D5D4_synthKeyStateUpdate
#undef synthPauseVolume
#define synthPauseVolume skies_fn_8026D5D4_synthPauseVolume
#undef synthSendKeyOff
#define synthSendKeyOff skies_fn_8026D5D4_synthSendKeyOff
#undef synthSetBpm
#define synthSetBpm skies_fn_8026D5D4_synthSetBpm
#undef synthSetMusicVolumeType
#define synthSetMusicVolumeType skies_fn_8026D5D4_synthSetMusicVolumeType
#undef synthStartSound
#define synthStartSound skies_fn_8026D5D4_synthStartSound
#undef synthStartSynthJobHandling
#define synthStartSynthJobHandling skies_fn_8026D5D4_synthStartSynthJobHandling
#undef synthVolume
#define synthVolume skies_fn_8026D5D4_synthVolume
#define LowPrecisionHandler fn_8026B64C
#define StartLayer fn_8026ABD4
#define ZeroOffsetHandler fn_8026BD90
#define adsrHandleLowPrecision fn_8027AC98
#define adsrRelease fn_8027A998
#define dataGetFX fn_80273AC8
#define dataGetKeymap fn_802739D0
#define dataGetLayer fn_80273A3C
#define do_voice_portamento fn_8026A934
#define hwFrameDone fn_802843E4
#define hwGetTimeOffset fn_802836C0
#define hwGetVirtualSampleID fn_80284408
#define hwIsActive fn_802836C8
#define hwKeyOff fn_80283B60
#define hwSetMesgCallback fn_802836E8
#define hwSetPitch fn_80283B88
#define hwSetPriority fn_802836F0
#define hwSetVolume fn_80283CB4
#define hwStart fn_80283B24
#define inpFXCopyCtrl fn_80282204
#define inpGetAuxA fn_80282B90
#define inpGetAuxB fn_80282C44
#define inpGetDoppler fn_80282950
#define inpGetMidiCtrl fn_80281E38
#define inpGetModulation fn_80282998
#define inpGetPanning fn_80282878
#define inpGetPedal fn_802829E0
#define inpGetPitchBend fn_80282908
#define inpGetPostAuxB fn_80282B00
#define inpGetPreAuxA fn_80282A28
#define inpGetPreAuxB fn_80282AB8
#define inpGetReverb fn_80282A70
#define inpGetSurPanning fn_802828C0
#define inpGetTremolo fn_80282B48
#define inpGetVolume fn_80282830
#define inpInit fn_80282CF8
#define inpSetMidiCtrl fn_8028161C
#define inpSetMidiCtrl14 fn_80281C24
#define inpSetMidiLastNote fn_80282318
#define macHandle fn_80277DC8
#define macInit fn_8027889C
#define macSampleEndNotify fn_80277F18
#define macSetExternalKeyoff fn_80277FC4
#define macSetPedalState fn_802780B4
#define macStart fn_80278464
#define salFree fn_802855E4
#define salMalloc fn_802855BC
#define seqMute fn_80267C0C
#define seqPause fn_80267408
#define seqStop fn_80267684
#define sndActive lbl_80347C80
#define sndConvertMs fn_80283418
#define sndGetPitch fn_8027A478
#define sndPitchUpOne fn_8027A43C
#define sndSin fn_802832E8
#define synthAuxACallback lbl_8032BD7C
#define synthAuxAMIDI lbl_80347C9C
#define synthAuxAMIDISet lbl_80347C94
#define synthAuxAUser lbl_8032BD5C
#define synthAuxBCallback lbl_8032BDBC
#define synthAuxBMIDI lbl_80347C8C
#define synthAuxBMIDISet lbl_80347C84
#define synthAuxBUser lbl_8032BD9C
#define synthFlags lbl_80347CAC
#define synthGlobalVariable lbl_8032BDEC
#define synthHWMessageHandler fn_8026D504
#define synthITDDefault lbl_8032BDDC
#define synthIdleWaitActive lbl_80347CB8
#define synthInfo lbl_8032B388
#define synthInitAllocationAids fn_8027970C
#define synthJobTable lbl_8032BBDC
#define synthJobTableIndex lbl_80347C81
#define synthMasterFader lbl_8032B59C
#define synthMasterFaderActiveFlags lbl_80347CA8
#define synthMasterFaderPauseActiveFlags lbl_80347CA4
#define synthMessageCallback lbl_80347CB4
#define synthRealTime lbl_80347CC0
#define synthTicksPerSecond lbl_8032B148
#define synthTrackVolume lbl_8032BB9C
#define synthVoice lbl_80347CB0
#define vidGetInternalId fn_80278E4C
#define vidInit fn_80278904
#define vidMakeNew fn_80278D48
#define vidMakeRoot fn_80278D34
#define vidRemoveVoiceReferences fn_802789E4
#define voiceInitLastStarted fn_8027A2F8
#define voiceKill fn_80279CC0
#define voiceSetLastStarted fn_8027A230
#define vsSampleEndNotify fn_8027B020
#define vsSampleStartNotify fn_8027ADD8
#include "synth.c"
