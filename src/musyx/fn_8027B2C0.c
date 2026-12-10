typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef unsigned long long u64;

typedef struct VirtualSampleInfo {
    u16 sample_id;
    u16 instance_id;
    union {
        struct {
            u32 offset_1;
            u32 length_1;
            u32 offset_2;
            u32 length_2;
        } update;
    } data;
} VirtualSampleInfo;

typedef struct VirtualSampleBuffer {
    u8 state;
    u8 hardware_id;
    u8 sample_type;
    u8 voice;
    u32 last_position;
    u32 final_good_samples;
    u32 final_position;
    VirtualSampleInfo info;
} VirtualSampleBuffer;

typedef u32 (*VirtualSampleCallback)(u8 reason, const VirtualSampleInfo* info);

typedef struct VirtualSamples {
    u8 buffer_count;
    u32 buffer_length;
    VirtualSampleBuffer stream_buffers[64];
    u8 voices[64];
    u16 next_instance_id;
    VirtualSampleCallback callback;
} VirtualSamples;

typedef struct MacroStep {
    u32 parameters[2];
} MacroStep;

typedef struct MacroCallStack {
    MacroStep* address;
    MacroStep* current_address;
} MacroCallStack;

typedef struct VoiceIdList {
    struct VoiceIdList* next;
    struct VoiceIdList* previous;
    u32 voice_id;
    u32 root;
} VoiceIdList;

typedef struct SynthQueue {
    struct SynthQueue* next;
    struct SynthQueue* previous;
    u8 voice;
    u8 job_table_index;
} SynthQueue;

typedef struct SynthLfo {
    u32 time;
    u32 period;
    s16 value;
    s16 last_value;
} SynthLfo;

typedef struct AdsrState {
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
} AdsrState;

typedef struct ControlSource {
    u8 midi_controller;
    u8 combine;
    s32 scale;
} ControlSource;

typedef struct ControlDestination {
    ControlSource sources[4];
    u16 old_value;
    u8 source_count;
} ControlDestination;

#pragma pack(push)
#pragma pack(4)
typedef struct SynthVoice {
    SynthQueue low_precision_job;
    SynthQueue zero_offset_job;
    SynthQueue event_job;
    u64 last_low_call_time;
    u64 last_zero_call_time;
    MacroStep* address;
    MacroStep* current_address;
    struct SynthVoice* next_macro_active;
    struct SynthVoice* previous_macro_active;
    struct SynthVoice* next_timed_macro;
    struct SynthVoice* previous_timed_macro;
    s32 macro_state;
    MacroStep* trap_event_addresses[3];
    MacroStep* trap_event_current_addresses[3];
    u8 trap_any_event;
    MacroCallStack call_stack[4];
    u8 call_stack_entry_count;
    u8 call_stack_index;
    u64 macro_start_time;
    u64 wait;
    u64 wait_time;
    u8 time_used_by_input;
    u16 loop;
    s32 local_variables[16];
    u32 child;
    u32 parent;
    u32 id;
    VoiceIdList* voice_id_list;
    VoiceIdList* voice_id_master_list;
    u16 allocation_id;
    u16 macro_id;
    u8 key_group;
    u32 last_voice_id;
    u8 priority;
    u16 age_speed;
    u32 age;
    u64 control_flags;
    u8 block;
    u8 effect;
    u8 volume_group;
    u8 studio;
    u8 track;
    u8 midi;
    u8 midi_set;
    u8 section;
    u32 sample_info;
    u32 playback_frequency;
    u16 current_note;
    s8 current_detune;
    u8 original_note;
    u8 last_note;
    u8 portamento_type;
    u16 portamento_last_controller_state;
    u32 portamento_duration;
    u32 portamento_current_pitch;
    u32 portamento_time;
    u8 vibrato_key_range;
    u8 vibrato_cent_range;
    u32 vibrato_period;
    u32 vibrato_current_time;
    s32 vibrato_current_offset;
    s16 vibrato_modulation_add_scale;
    u32 volume;
    u32 original_volume;
    float last_volume_fader_scale;
    u32 last_pan;
    u32 last_surround_pan;
    float tremolo_current_scale;
    u16 tremolo_scale;
    u16 tremolo_modulation_add_scale;
    u32 panning[2];
    s32 pan_delta[2];
    u32 pan_target[2];
    u32 pan_time[2];
    u8 reverb_volume_scale;
    u8 reverb_volume_offset;
    u8 volume_table;
    u8 initial_time_delay_mode;
    s32 envelope_delta;
    u32 envelope_target;
    u32 envelope_current;
    u32 sweep_offset[2];
    s32 sweep_add[2];
    s32 sweep_counter[2];
    u8 sweep_number[2];
    SynthLfo lfo[2];
    u8 lfo_used_by_input[2];
    u8 pitch_bend_lower_key_range;
    u8 pitch_bend_upper_key_range;
    u16 pitch_bend_last;
    AdsrState pitch_adsr;
    s16 pitch_adsr_range;
    u16 current_pitch;
    struct {
        u8 volume;
        u8 pan;
        u8 midi;
        u8 midi_set;
        u8 section;
        u8 track;
        u8 volume_group;
        u8 studio;
        u8 initial_time_delay_mode;
    } setup;
    u32 midi_dirty_flags;
    ControlDestination input_volume;
    ControlDestination input_panning;
    ControlDestination input_surround_panning;
    ControlDestination input_pitch_bend;
    ControlDestination input_doppler;
    ControlDestination input_modulation;
    ControlDestination input_pedal;
    ControlDestination input_portamento;
    ControlDestination input_pre_aux_a;
    ControlDestination input_reverb;
    ControlDestination input_pre_aux_b;
    ControlDestination input_post_aux_b;
    ControlDestination input_tremolo;
    u8 message_count;
    u8 message_read;
    u8 message_write;
    s32 message_queue[4];
    u16 current_output_volume;
} SynthVoice;
#pragma pack(pop)

extern VirtualSamples lbl_80339648;
extern SynthVoice* lbl_80347CB0;

extern void fn_80277F18(SynthVoice* voice);
extern void fn_80279CC0(u32 voice);
extern void fn_8027B0C8(VirtualSampleBuffer* buffer, u32 current_position);
extern unsigned char fn_80283AD4(u32 voice);
extern u32 fn_80284070(u32 voice);
extern u32 fn_80284408(u32 voice);
extern u32 fn_80284430(u32 voice);
extern void fn_802838B8(s32 voice);

void fn_8027B2C0(void) {
    u32 i;
    u32 current_position;
    u32 real_current_position;
    VirtualSampleBuffer* buffer;
    u32 next_samples;

    if (lbl_80339648.callback == 0) {
        return;
    }

    for (i = 0; i < 64; ++i) {
        if (lbl_80339648.voices[i] != 0xFF && fn_80283AD4(i) != 0) {
            buffer = &lbl_80339648
                          .stream_buffers[lbl_80339648.voices[i]];
            real_current_position = fn_80284070(i);
            current_position = buffer->sample_type == 5
                                   ? (real_current_position / 14) * 14
                                   : real_current_position;

            switch (buffer->state) {
            case 1:
                fn_8027B0C8(buffer, current_position);
                break;
            case 2:
            case 3:
                if (((buffer->info.instance_id << 8) | buffer->voice) ==
                    fn_80284408(buffer->voice)) {
                    fn_8027B0C8(buffer, current_position);

                    if (real_current_position >= buffer->final_position) {
                        buffer->final_good_samples -=
                            real_current_position - buffer->final_position;
                    } else {
                        buffer->final_good_samples -=
                            lbl_80339648.buffer_length -
                            (buffer->final_position - real_current_position);
                    }

                    buffer->final_position = real_current_position;
                    next_samples =
                        (lbl_80347CB0[buffer->voice].current_pitch * 160 +
                         0xFFF) /
                        4096;
                    if ((s32)next_samples >
                        (s32)buffer->final_good_samples) {
                        if (!fn_80284430(buffer->voice)) {
                            if (buffer->state == 2) {
                                fn_802838B8(buffer->voice);
                                fn_80277F18(&lbl_80347CB0[buffer->voice]);
                            } else {
                                fn_80279CC0(buffer->voice);
                            }
                        }

                        buffer->state = 0;
                        lbl_80339648.voices[buffer->voice] = 0xFF;
                    }
                } else {
                    buffer->state = 0;
                    lbl_80339648.voices[buffer->voice] = 0xFF;
                }
                break;
            }
        }
    }
}
