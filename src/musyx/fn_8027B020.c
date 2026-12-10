typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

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

extern VirtualSamples lbl_80339648;

static inline void free_virtual_sample_buffer(int buffer_index_wide) { u8 buffer_index = (u8)buffer_index_wide; /* skies: narrowed on entry, as on PowerPC */
    lbl_80339648.stream_buffers[buffer_index].state = 0;
    lbl_80339648
        .voices[lbl_80339648.stream_buffers[buffer_index].voice] = 0xFF;
}

void fn_8027B020(u32 public_id) {
    u8 buffer_index;
    u8 voice;

    if (public_id != (u32)-1) {
        voice = public_id;
        buffer_index = lbl_80339648.voices[voice];
        if (buffer_index != 0xFF) {
            if (lbl_80339648.stream_buffers[buffer_index].info.instance_id ==
                ((public_id >> 8) & 0xFFFF)) {
                if (lbl_80339648.callback != 0) {
                    lbl_80339648.callback(
                        2,
                        &lbl_80339648.stream_buffers[buffer_index].info);
                }
                free_virtual_sample_buffer(buffer_index);
            }
        }
    }
}
