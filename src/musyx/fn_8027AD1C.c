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

void fn_8027AD1C(void) {
    u32 i;

    lbl_80339648.buffer_count = 0;
    for (i = 0; i < 64; ++i) {
        lbl_80339648.voices[i] = 0xFF;
    }

    lbl_80339648.next_instance_id = 0;
    lbl_80339648.callback = 0;
}
