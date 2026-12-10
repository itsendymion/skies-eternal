typedef signed int s32;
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

void fn_8027B0C8(VirtualSampleBuffer* buffer, u32 current_position) {
    u32 length;
    u32 offset;

    if (buffer->last_position == current_position) {
        return;
    }

    if ((s32)buffer->last_position < current_position) {
        switch (buffer->sample_type) {
        case 5:
            buffer->info.data.update.offset_1 =
                (buffer->last_position / 14) * 8;
            buffer->info.data.update.length_1 =
                current_position - buffer->last_position;
            buffer->info.data.update.offset_2 = 0;
            buffer->info.data.update.length_2 = 0;
            if ((length = lbl_80339648.callback(1, &buffer->info)) != 0) {
                offset = buffer->last_position + length;
                buffer->last_position = offset % lbl_80339648.buffer_length;
            }
            break;
        }
    } else if (current_position == 0) {
        switch (buffer->sample_type) {
        case 5:
            buffer->info.data.update.offset_1 =
                (buffer->last_position / 14) * 8;
            buffer->info.data.update.length_1 =
                lbl_80339648.buffer_length - buffer->last_position;
            buffer->info.data.update.offset_2 = 0;
            buffer->info.data.update.length_2 = 0;
            if ((length = lbl_80339648.callback(1, &buffer->info)) != 0) {
                offset = buffer->last_position + length;
                buffer->last_position = offset % lbl_80339648.buffer_length;
            }
            break;
        }
    } else {
        switch (buffer->sample_type) {
        case 5:
            buffer->info.data.update.offset_1 =
                (buffer->last_position / 14) * 8;
            buffer->info.data.update.length_1 =
                lbl_80339648.buffer_length - buffer->last_position;
            buffer->info.data.update.offset_2 = 0;
            buffer->info.data.update.length_2 = current_position;
            if ((length = lbl_80339648.callback(1, &buffer->info)) != 0) {
                offset = buffer->last_position + length;
                buffer->last_position = offset % lbl_80339648.buffer_length;
            }
            break;
        }
    }
}
