#define SND_FILTER int

#define voiceSetPriority fn_80278E9C

/* skies: function selection keeps only fn_80278E9C (tools/port/transforms.py) */
#undef synthInitAllocationAids
#define synthInitAllocationAids skies_fn_80278E9C_synthInitAllocationAids
#undef synthKillAllVoices
#define synthKillAllVoices skies_fn_80278E9C_synthKillAllVoices
#undef synthKillVoicesByMacroReferences
#define synthKillVoicesByMacroReferences skies_fn_80278E9C_synthKillVoicesByMacroReferences
#undef vidGetInternalId
#define vidGetInternalId skies_fn_80278E9C_vidGetInternalId
#undef vidInit
#define vidInit skies_fn_80278E9C_vidInit
#undef vidMakeNew
#define vidMakeNew skies_fn_80278E9C_vidMakeNew
#undef vidMakeRoot
#define vidMakeRoot skies_fn_80278E9C_vidMakeRoot
#undef vidRemoveVoiceReferences
#define vidRemoveVoiceReferences skies_fn_80278E9C_vidRemoveVoiceReferences
#undef voiceAllocate
#define voiceAllocate skies_fn_80278E9C_voiceAllocate
#undef voiceBlock
#define voiceBlock skies_fn_80278E9C_voiceBlock
#undef voiceFree
#define voiceFree skies_fn_80278E9C_voiceFree
#undef voiceInitLastStarted
#define voiceInitLastStarted skies_fn_80278E9C_voiceInitLastStarted
#undef voiceIsLastStarted
#define voiceIsLastStarted skies_fn_80278E9C_voiceIsLastStarted
#undef voiceKill
#define voiceKill skies_fn_80278E9C_voiceKill
#undef voiceKillSound
#define voiceKillSound skies_fn_80278E9C_voiceKillSound
#undef voiceRemovePriority
#define voiceRemovePriority skies_fn_80278E9C_voiceRemovePriority
#undef voiceResetLastStarted
#define voiceResetLastStarted skies_fn_80278E9C_voiceResetLastStarted
#undef voiceSetLastStarted
#define voiceSetLastStarted skies_fn_80278E9C_voiceSetLastStarted
#undef voiceUnblock
#define voiceUnblock skies_fn_80278E9C_voiceUnblock
#define hwBreak fn_802838B8
#define hwIsActive fn_802836C8
#define hwSetPriority fn_802836F0
#define macMakeInactive fn_80278368
#define sndActive lbl_80347C80
#define streamKill fn_8026ECCC
#define synthIdleWaitActive lbl_80347CB8
#define synthInfo lbl_8032B388
#define synthVoice lbl_80347CB0
#define synth_last_fxstarted lbl_80339588
#define synth_last_started lbl_803395C8
#define vidFree lbl_80347D38
#define vidRoot lbl_80347D3C
#define voiceFxRunning lbl_80347D47
#define voiceListInsert lbl_80347D48
#define voiceListRoot lbl_80347D49
#define voiceMusicRunning lbl_80347D46
#define voicePrioSortRootListRoot lbl_80347D44
#include "synthvoice.c"
