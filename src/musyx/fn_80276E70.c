#define SND_FILTER int

#define macHandleActive fn_80276E70

/* skies: function selection keeps only fn_80276E70 (tools/port/transforms.py) */
#undef macHandle
#define macHandle skies_fn_80276E70_macHandle
#undef macInit
#define macInit skies_fn_80276E70_macInit
#undef macMakeActive
#define macMakeActive skies_fn_80276E70_macMakeActive
#undef macMakeInactive
#define macMakeInactive skies_fn_80276E70_macMakeInactive
#undef macPostMessage
#define macPostMessage skies_fn_80276E70_macPostMessage
#undef macSampleEndNotify
#define macSampleEndNotify skies_fn_80276E70_macSampleEndNotify
#undef macSetExternalKeyoff
#define macSetExternalKeyoff skies_fn_80276E70_macSetExternalKeyoff
#undef macSetPedalState
#define macSetPedalState skies_fn_80276E70_macSetPedalState
#undef macStart
#define macStart skies_fn_80276E70_macStart
#undef varGet
#define varGet skies_fn_80276E70_varGet
#undef varGet32
#define varGet32 skies_fn_80276E70_varGet32
#undef varSet
#define varSet skies_fn_80276E70_varSet
#undef varSet32
#define varSet32 skies_fn_80276E70_varSet32
#define DebugMacroSteps lbl_80347D30
#define DoSetPitch fn_80274758
#define adsrConvertTimeCents fn_8027A55C
#define adsrSetup fn_8027A820
#define dataGetCurve fn_80273974
#define dataGetMacro fn_802737A0
#define dataGetSample fn_8027383C
#define dspDLSVolTab lbl_802FD6BC
#define hwBreak fn_802838B8
#define hwFrq2Pitch fn_8028420C
#define hwInitSamplePlayback fn_80283704
#define hwIsActive fn_802836C8
#define hwSetADSR fn_80283908
#define hwSetPolyPhaseFilter fn_80283C2C
#define hwSetPriority fn_802836F0
#define hwSetSRCType fn_80283C00
#define inpAddCtrl fn_8028216C
#define inpGetChannelDefaults fn_802820FC
#define inpGetExCtrl fn_80282FEC
#define inpGetMidiCtrl fn_80281E38
#define inpGetMidiLastNote fn_80282354
#define inpGetModulation fn_80282998
#define inpInit fn_80282CF8
#define inpResetChannelDefaults fn_80282130
#define inpResetMidiCtrl fn_80281D48
#define inpSetExCtrl fn_802830E8
#define inpSetGlobalMIDIDirtyFlag fn_802815F8
#define inpSetMidiCtrl fn_8028161C
#define inpSetMidiLastNote fn_80282318
#define macActiveMacroRoot lbl_80347D2C
#define macRealTime lbl_80347D20
#define macTimeQueueRoot lbl_80347D28
#define mcmdAddKey fn_80274308
#define mcmdAuxAFXSelect fn_802762A0
#define mcmdAuxBFXSelect fn_8027641C
#define mcmdDopplerSelect fn_80276098
#define mcmdEnvelope fn_80275164
#define mcmdFadeIn fn_80275294
#define mcmdGetVID fn_80276D14
#define mcmdGosub fn_80273F58
#define mcmdIfVarCompare fn_80276984
#define mcmdLoop fn_80274028
#define mcmdModWheelSelect fn_80275878
#define mcmdPanningSelect fn_80275670
#define mcmdPedalSelect fn_8027597C
#define mcmdPitchWheelSelect fn_80275774
#define mcmdPlayMacro fn_8027417C
#define mcmdPortamento fn_80276598
#define mcmdPortamentoSelect fn_80275A80
#define mcmdPostAuxBSelect fn_80275E90
#define mcmdPreAuxASelect fn_80275C88
#define mcmdPreAuxBSelect fn_80275D8C
#define mcmdRandomKey fn_802753D0
#define mcmdReverbSelect fn_80275B84
#define mcmdScaleVolume fn_80275030
#define mcmdSendMessage fn_80276AD0
#define mcmdSetADSR fn_802748F8
#define mcmdSetADSRFromCtrl fn_80274B50
#define mcmdSetKeyGroup fn_80276D94
#define mcmdSetPanning fn_80274EF8
#define mcmdSetPitchADSR fn_80274C7C
#define mcmdSetSurroundPanning fn_80274F94
#define mcmdStartSample fn_802743E0
#define mcmdSurroundPanningSelect fn_80275F94
#define mcmdTremoloSelect fn_8027619C
#define mcmdVarCalculation fn_80276764
#define mcmdVibrato fn_802745DC
#define mcmdVolumeSelect fn_8027556C
#define mcmdWait fn_80273C68
#define seqGetMIDIPriority fn_8026DDC8
#define sndConvert2Ms fn_80283470
#define sndConvertMs fn_80283418
#define sndConvertTicks fn_80283428
#define sndRand fn_802832CC
#define synthFXCloneMidiSetup fn_8026CE4C
#define synthForceLowPrecisionUpdate fn_8026C640
#define synthGlobalVariable lbl_8032BDEC
#define synthInfo lbl_8032B388
#define synthInitPortamento fn_8026A8BC
#define synthKeyStateUpdate fn_8026C684
#define synthMessageCallback lbl_80347CB4
#define synthStartSynthJobHandling fn_8026C5DC
#define synthVoice lbl_80347CB0
#define vidGetInternalId fn_80278E4C
#define vidMakeNew fn_80278D48
#define vidRemoveVoiceReferences fn_802789E4
#define voiceAllocate fn_802790E8
#define voiceFree fn_80279548
#define voiceIsLastStarted fn_8027A1BC
#define voiceKill fn_80279CC0
#define voiceSetLastStarted fn_8027A230
#define voiceSetPriority fn_80278E9C
#undef macHandleActive
#define macHandleActive skies_fn_80276E70_selected
#include "synthmacros.c"
/* skies: the selected function is static in the included file; export it */
void fn_80276E70(SYNTH_VOICE* svoice) { skies_fn_80276E70_selected(svoice); }
