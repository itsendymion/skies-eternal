#define SND_FILTER int

#define seqVolume fn_80267CC8
#define seqFreeRoot lbl_80347C74
#define seqActiveRoot lbl_80347C7C
#define synthVolume fn_8026CF58
#define synthSetMusicVolumeType fn_8026D4DC
#define synthSetBpm fn_8026A844
#define synthTrackVolume lbl_8032BB9C
#define inpResetMidiCtrl fn_80281D48
#define inpResetChannelDefaults fn_80282130
#define seqMIDIPriority lbl_8032B048
#define curSeqId lbl_80347C68
#define inpSetMidiCtrl fn_8028161C
#define StartPause fn_802673A4
#define cseq lbl_80347C70
#define InitTrackEvents fn_80269698
#define seqPausedRoot lbl_80347C78
#define seq_next_id lbl_80347C60
#define seqInstance lbl_8031ED08

/* skies: function selection keeps only fn_80267CC8 (tools/port/transforms.py) */
#undef seqContinue
#define seqContinue skies_fn_80267CC8_seqContinue
#undef seqCrossFade
#define seqCrossFade skies_fn_80267CC8_seqCrossFade
#undef seqGetPrivateId
#define seqGetPrivateId skies_fn_80267CC8_seqGetPrivateId
#undef seqHandle
#define seqHandle skies_fn_80267CC8_seqHandle
#undef seqInit
#define seqInit skies_fn_80267CC8_seqInit
#undef seqKillAllInstances
#define seqKillAllInstances skies_fn_80267CC8_seqKillAllInstances
#undef seqKillInstancesByGroupID
#define seqKillInstancesByGroupID skies_fn_80267CC8_seqKillInstancesByGroupID
#undef seqMute
#define seqMute skies_fn_80267CC8_seqMute
#undef seqPause
#define seqPause skies_fn_80267CC8_seqPause
#undef seqSpeed
#define seqSpeed skies_fn_80267CC8_seqSpeed
#undef seqStartPlay
#define seqStartPlay skies_fn_80267CC8_seqStartPlay
#undef seqStop
#define seqStop skies_fn_80267CC8_seqStop
#define inpSetMidiCtrl14 fn_80281C24
#define seqPlaySong fn_8027BDC0
#define sndFXCheck fn_8026DDE4
#define sndSeqContinue fn_8026DC54
#define sndSeqMute fn_8026DC8C
#define sndSeqPlayEx fn_8027BF0C
#define sndSeqSpeed fn_8026DC0C
#define sndSeqVolume fn_8026DCE4
#define synthITDDefault lbl_8032BDDC
#define synthIsFadeOutActive fn_8026D488
#define synthSendKeyOff fn_8026CED0
#define synthStartSound fn_8026B1F0
#define voiceKillSound fn_80279EF4
#include "seq.c"
