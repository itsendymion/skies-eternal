#ifndef MUSYX_DSPCTRL_TYPES_H
#define MUSYX_DSPCTRL_TYPES_H

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct SalVolumeInfo {
    float volume_left;
    float volume_right;
    float volume_surround;
    float volume_aux_a_left;
    float volume_aux_a_right;
    float volume_aux_a_surround;
    float volume_aux_b_left;
    float volume_aux_b_right;
    float volume_aux_b_surround;
} SalVolumeInfo;

typedef struct SampleInfo {
    u32 format;
    void *address;
    void *extra_data;
    u32 offset;
    u32 length;
    u32 loop_offset;
    u32 loop_length;
    u8 compression_type;
} SampleInfo;

typedef struct VirtualSampleInfo {
    void *loop_buffer_address;
    u32 loop_buffer_length;
    u8 in_loop_buffer;
} VirtualSampleInfo;

typedef struct AdsrVariables {
    u8 mode;
    u8 state;
    u32 counter;
    s32 current_volume;
    s32 current_index;
    s32 current_delta;
    union {
        struct {
            u32 attack_time;
            u32 decay_time;
            u16 sustain_level;
            u32 release_time;
            u16 cutoff;
            u8 attack_mode;
        } dls;
        struct {
            u32 attack_time;
            u32 decay_time;
            u16 sustain_level;
            u32 release_time;
        } linear;
    } data;
} AdsrVariables;

typedef struct DspMix {
    u16 volume_left;
    u16 delta_left;
    u16 volume_right;
    u16 delta_right;
    u16 volume_aux_a_left;
    u16 delta_aux_a_left;
    u16 volume_aux_a_right;
    u16 delta_aux_a_right;
    u16 volume_aux_b_left;
    u16 delta_aux_b_left;
    u16 volume_aux_b_right;
    u16 delta_aux_b_right;
    u16 volume_aux_b_surround;
    u16 delta_aux_b_surround;
    u16 volume_surround;
    u16 delta_surround;
    u16 volume_aux_a_surround;
    u16 delta_aux_a_surround;
} DspMix;

typedef struct DspItd {
    u16 flag;
    u16 buffer_high;
    u16 buffer_low;
    u16 shift_left;
    u16 shift_right;
    u16 target_shift_left;
    u16 target_shift_right;
} DspItd;

typedef struct DspUpdate {
    u16 update_numbers[5];
    u16 data_high;
    u16 data_low;
} DspUpdate;

typedef struct DspDepop {
    u16 left;
    u16 aux_a_left;
    u16 aux_b_left;
    u16 right;
    u16 aux_a_right;
    u16 aux_b_right;
    u16 surround;
    u16 aux_a_surround;
    u16 aux_b_surround;
} DspDepop;

typedef struct DspParameterBlockPrefix {
    u16 next_high;
    u16 next_low;
    u16 current_high;
    u16 current_low;
    u16 source_select;
    u16 coefficient_select;
    u16 mixer_control;
    u16 state;
    u16 loop_type;
    DspMix mix;
    DspItd itd;
    DspUpdate update;
    DspDepop depop;
} DspParameterBlockPrefix;

typedef struct DspVoice {
    DspParameterBlockPrefix *parameter_block;
    void *patch_data;
    void *itd_buffer;
    struct DspVoice *next;
    struct DspVoice *previous;
    struct DspVoice *next_alien;
    u32 message_callback_user_value;
    u32 priority;
    u32 current_address;
    u32 changed[5];
    u32 pitch[5];
    u16 volume_left;
    u16 volume_right;
    u16 volume_surround;
    u16 volume_aux_a_left;
    u16 volume_aux_a_right;
    u16 volume_aux_a_surround;
    u16 volume_aux_b_left;
    u16 volume_aux_b_right;
    u16 volume_aux_b_surround;
    u16 last_volume_left;
    u16 last_volume_right;
    u16 last_volume_surround;
    u16 last_volume_aux_a_left;
    u16 last_volume_aux_a_right;
    u16 last_volume_aux_a_surround;
    u16 last_volume_aux_b_left;
    u16 last_volume_aux_b_right;
    u16 last_volume_aux_b_surround;
    u16 sample_id;
    SampleInfo sample_info;
    VirtualSampleInfo virtual_sample_info;
    u8 stream_loop_predictor_scale;
    AdsrVariables adsr;
    u16 source_type_select;
    u16 source_coefficient_select;
    u16 itd_shift_left;
    u16 itd_shift_right;
    u8 single_offset;
    struct {
        u32 position_high;
        u32 position_low;
        u32 pitch;
    } play_info;
    struct {
        u8 pitch;
        u8 volume;
        u8 volume_aux_a;
        u8 volume_aux_b;
    } last_update;
    u32 virtual_sample_id;
    u8 state;
    u8 post_break;
    u8 startup_break;
    u8 studio;
    u32 flags;
} DspVoice;

typedef struct HostDepopSum {
    s32 left;
    s32 right;
    s32 surround;
    s32 aux_a_left;
    s32 aux_a_right;
    s32 aux_a_surround;
    s32 aux_b_left;
    s32 aux_b_right;
    s32 aux_b_surround;
} HostDepopSum;

typedef struct StudioInputDescription {
    u8 volume;
    u8 volume_aux_a;
    u8 volume_aux_b;
    u8 source_studio;
} StudioInputDescription;

typedef struct StudioInput {
    u8 studio;
    u16 volume;
    u16 volume_aux_a;
    u16 volume_aux_b;
    StudioInputDescription *description;
} StudioInput;

typedef struct AuxInfo {
    union {
        struct {
            s32 *left;
            s32 *right;
            s32 *surround;
        } buffer_update;
        struct {
            u16 parameters[4];
        } parameter_update;
    } data;
} AuxInfo;

typedef void (*AuxCallback)(u8 reason, AuxInfo *info, void *user);

typedef struct DspStudio {
    void *parameter_block;
    HostDepopSum host_depop_sum;
    s32 *main_buffer[2];
    s32 *aux_a_buffer[3];
    s32 *aux_b_buffer[3];
    DspVoice *voice_root;
    DspVoice *alien_voice_root;
    u8 state;
    u8 is_master;
    u8 input_count;
    s32 type;
    StudioInput inputs[7];
    AuxCallback aux_a_handler;
    AuxCallback aux_b_handler;
    void *aux_a_user;
    void *aux_b_user;
} DspStudio;

extern DspStudio lbl_8033A598[];

void fn_8027F090(DspVoice *voice);

#endif
