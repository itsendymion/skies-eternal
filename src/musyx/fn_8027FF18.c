#define SND_FILTER int
#define CalcEmitter fn_8027FF18

/* skies: function selection keeps only fn_8027FF18 (tools/port/transforms.py) */
#undef AddRunningEmitter
#define AddRunningEmitter skies_fn_8027FF18_AddRunningEmitter
#undef AddStartingEmitter
#define AddStartingEmitter skies_fn_8027FF18_AddStartingEmitter
#undef ClearStartList
#define ClearStartList skies_fn_8027FF18_ClearStartList
#undef StartContinousEmitters
#define StartContinousEmitters skies_fn_8027FF18_StartContinousEmitters
#undef s3dExit
#define s3dExit skies_fn_8027FF18_s3dExit
#undef s3dHandle
#define s3dHandle skies_fn_8027FF18_s3dHandle
#undef s3dInit
#define s3dInit skies_fn_8027FF18_s3dInit
#undef s3dKillAllEmitter
#define s3dKillAllEmitter skies_fn_8027FF18_s3dKillAllEmitter
#undef s3dKillEmitterByFXID
#define s3dKillEmitterByFXID skies_fn_8027FF18_s3dKillEmitterByFXID
#undef sndAddDoor
#define sndAddDoor skies_fn_8027FF18_sndAddDoor
#undef sndAddEmitter
#define sndAddEmitter skies_fn_8027FF18_sndAddEmitter
#undef sndAddEmitter2Studio
#define sndAddEmitter2Studio skies_fn_8027FF18_sndAddEmitter2Studio
#undef sndAddEmitter2StudioEx
#define sndAddEmitter2StudioEx skies_fn_8027FF18_sndAddEmitter2StudioEx
#undef sndAddEmitter2StudioPara
#define sndAddEmitter2StudioPara skies_fn_8027FF18_sndAddEmitter2StudioPara
#undef sndAddEmitter2StudioParaEx
#define sndAddEmitter2StudioParaEx skies_fn_8027FF18_sndAddEmitter2StudioParaEx
#undef sndAddEmitterEx
#define sndAddEmitterEx skies_fn_8027FF18_sndAddEmitterEx
#undef sndAddEmitterPara
#define sndAddEmitterPara skies_fn_8027FF18_sndAddEmitterPara
#undef sndAddEmitterParaEx
#define sndAddEmitterParaEx skies_fn_8027FF18_sndAddEmitterParaEx
#undef sndAddListener
#define sndAddListener skies_fn_8027FF18_sndAddListener
#undef sndAddListenerEx
#define sndAddListenerEx skies_fn_8027FF18_sndAddListenerEx
#undef sndAddRoom
#define sndAddRoom skies_fn_8027FF18_sndAddRoom
#undef sndCheckEmitter
#define sndCheckEmitter skies_fn_8027FF18_sndCheckEmitter
#undef sndEmitterVoiceID
#define sndEmitterVoiceID skies_fn_8027FF18_sndEmitterVoiceID
#undef sndGet3DParameters
#define sndGet3DParameters skies_fn_8027FF18_sndGet3DParameters
#undef sndRemoveDoor
#define sndRemoveDoor skies_fn_8027FF18_sndRemoveDoor
#undef sndRemoveEmitter
#define sndRemoveEmitter skies_fn_8027FF18_sndRemoveEmitter
#undef sndRemoveListener
#define sndRemoveListener skies_fn_8027FF18_sndRemoveListener
#undef sndRemoveRoom
#define sndRemoveRoom skies_fn_8027FF18_sndRemoveRoom
#undef sndSetup3DStudios
#define sndSetup3DStudios skies_fn_8027FF18_sndSetup3DStudios
#undef sndUpdateEmitter
#define sndUpdateEmitter skies_fn_8027FF18_sndUpdateEmitter
#undef sndUpdateListener
#define sndUpdateListener skies_fn_8027FF18_sndUpdateListener
#undef sndUpdateRoom
#define sndUpdateRoom skies_fn_8027FF18_sndUpdateRoom
#define CheckRoomStatus fn_8027FA64
#define hwDisableIrq fn_80285544
#define hwEnableIrq fn_8028550C
#define next lbl_80346930
#define runList lbl_8033B078
#define runListNum lbl_80347D98
#define s3dCallCnt lbl_80347DB4
#define s3dDoorRoot lbl_80347DA4
#define s3dEmitterRoot lbl_80347DB0
#define s3dListenerRoot lbl_80347DAC
#define s3dRoomRoot lbl_80347DA8
#define s3dUseMaxVoices lbl_80347D9B
#define salApplyMatrix fn_80281498
#define salNormalizeVector fn_80281544
#define sndActive lbl_80347C80
#define sndFXCheck fn_8026DDE4
#define snd_base_studio lbl_80347D9D
#define snd_max_studios lbl_80347D9C
#define snd_used_studios lbl_80347DA0
#define startGroup lbl_8033AC78
#define startGroupNum lbl_80347D9A
#define startListNum lbl_8033B378
#define startListNumnum lbl_80347D99
#define synthActivateStudio fn_8026E0FC
#define synthAddStudioInput fn_8026E294
#define synthDeactivateStudio fn_8026E1A4
#define synthFXSetCtrl fn_8026CC84
#define synthFXSetCtrl14 fn_8026CD68
#define synthFXStart fn_8026CBBC
#define synthRemoveStudioInput fn_8026E2B4
#define synthSendKeyOff fn_8026CED0
#define vidGetInternalId fn_80278E4C
#undef CalcEmitter
#define CalcEmitter skies_fn_8027FF18_selected
#include "snd3d.c"
/* skies: the selected function is static in the included file; export it */
void fn_8027FF18(struct SND_EMITTER* em, f32* vol, f32* doppler, f32* xPan, f32* yPan, f32* zPan) { skies_fn_8027FF18_selected(em, vol, doppler, xPan, yPan, zPan); }
