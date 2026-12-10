#define SND_FILTER int
#define sndPushGroup fn_8027B758

/* skies: function selection keeps only fn_8027B758 (tools/port/transforms.py) */
#undef dataInitStack
#define dataInitStack skies_fn_8027B758_dataInitStack
#undef seqPlaySong
#define seqPlaySong skies_fn_8027B758_seqPlaySong
#undef sndPopGroup
#define sndPopGroup skies_fn_8027B758_sndPopGroup
#undef sndSeqPlayEx
#define sndSeqPlayEx skies_fn_8027B758_sndSeqPlayEx
#undef sndSetSampleDataUploadCallback
#define sndSetSampleDataUploadCallback skies_fn_8027B758_sndSetSampleDataUploadCallback
#define InsertData fn_8027B4DC
#define dataAddSampleReference fn_80272E20
#define dataInsertCurve fn_80272650
#define dataInsertFX fn_80272F90
#define dataInsertKeymap fn_80271ED8
#define dataInsertLayer fn_80272244
#define dataInsertMacro fn_80273208
#define dataInsertSDir fn_802729D0
#define dataRemoveCurve fn_80272854
#define dataRemoveFX fn_802730AC
#define dataRemoveKeymap fn_802720C8
#define dataRemoveLayer fn_8027248C
#define dataRemoveMacro fn_8027350C
#define dataRemoveSDir fn_80272B58
#define dataRemoveSampleReference fn_80272EF8
#define gs lbl_80339F98
#define hwDisableIrq fn_80285544
#define hwEnableIrq fn_8028550C
#define hwSyncSampleMem fn_802843C4
#define hwTransAddr fn_80284208
#define s3dKillEmitterByFXID fn_802804EC
#define seqKillInstancesByGroupID fn_80267990
#define seqStartPlay fn_802668E0
#define sndActive lbl_80347C80
#define sp lbl_80347D50
#define synthKillVoicesByMacroReferences fn_8027A060
#include "s_data.c"
