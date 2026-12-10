#define SND_FILTER int
#define SortVoices fn_8027CB9C

/* skies: function selection keeps only fn_8027CB9C (tools/port/transforms.py) */
#undef salActivateStudio
#define salActivateStudio skies_fn_8027CB9C_salActivateStudio
#undef salActivateVoice
#define salActivateVoice skies_fn_8027CB9C_salActivateVoice
#undef salAddStudioInput
#define salAddStudioInput skies_fn_8027CB9C_salAddStudioInput
#undef salBuildCommandList
#define salBuildCommandList skies_fn_8027CB9C_salBuildCommandList
#undef salDeactivateStudio
#define salDeactivateStudio skies_fn_8027CB9C_salDeactivateStudio
#undef salDeactivateVoice
#define salDeactivateVoice skies_fn_8027CB9C_salDeactivateVoice
#undef salExitDspCtrl
#define salExitDspCtrl skies_fn_8027CB9C_salExitDspCtrl
#undef salHandleAuxProcessing
#define salHandleAuxProcessing skies_fn_8027CB9C_salHandleAuxProcessing
#undef salInitDspCtrl
#define salInitDspCtrl skies_fn_8027CB9C_salInitDspCtrl
#undef salInitHRTFBuffer
#define salInitHRTFBuffer skies_fn_8027CB9C_salInitHRTFBuffer
#undef salReconnectVoice
#define salReconnectVoice skies_fn_8027CB9C_salReconnectVoice
#undef salRemoveStudioInput
#define salRemoveStudioInput skies_fn_8027CB9C_salRemoveStudioInput
#undef salSynthSendMessage
#define salSynthSendMessage skies_fn_8027CB9C_salSynthSendMessage
#define DCStoreRangeNoSync fn_80232EF0
#define DoDepopFade fn_8027C814
#define HandleDepopVoice fn_8027C8C0
#define adsrHandle fn_8027AB00
#define adsrRelease fn_8027A998
#define adsrSetup fn_8027A820
#define adsrStartRelease fn_8027A848
#define aramGetZeroBuffer fn_802849D4
#define dspARAMZeroBuffer lbl_80347D58
#define dspCmdCurBase lbl_80347D68
#define dspCmdFirstSize lbl_80347D74
#define dspCmdLastBase lbl_80347D60
#define dspCmdLastLoad lbl_80347D5C
#define dspCmdLastSize lbl_80347D64
#define dspCmdList lbl_80347D78
#define dspCmdMaxPtr lbl_80347D6C
#define dspCmdPtr lbl_80347D70
#define dspHRTFOn lbl_80347D7C
#define dspMixerCycles lbl_802DA8B0
#define dspSRCCycles lbl_802FD8C0
#define dspStudio lbl_8033A598
#define dspSurround lbl_80347D84
#define salAuxFrame lbl_80347DC6
#define salCheckVolErrorAndResetDelta fn_8027C664
#define salFrame lbl_80347DC7
#define salFree fn_802855E4
#define salMalloc fn_802855BC
#define salMaxStudioNum lbl_80347DC4
#define salMessageCallback lbl_80347D90
#define sal_setup_dspvol fn_8027C758
#define sal_update_hostplayinfo fn_8027C7A0
#define sp lbl_80347D50
#undef SortVoices
#define SortVoices skies_fn_8027CB9C_selected
#include "hw_dspctrl.c"
/* skies: the selected function is static in the included file; export it */
void fn_8027CB9C(DSPvoice** voices, long l, long r) { skies_fn_8027CB9C_selected(voices, l, r); }
