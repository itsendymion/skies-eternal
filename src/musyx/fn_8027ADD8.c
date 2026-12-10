typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned int skies_size_t;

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

extern void fn_80283AB4(u32 voice, void* address, u32 length);
extern u8 fn_80283AE8(u32 voice);
extern u16 fn_80283AFC(u32 voice);
extern skies_size_t fn_80284F94(int buffer_index, skies_size_t* value_out);

static inline u16 vsNewInstanceID(void) {
    u8 i;
    u16 instance_id;

    do {
        instance_id = lbl_80339648.next_instance_id++;
        i = 0;
        for (; i < lbl_80339648.buffer_count; ++i) {
            if (lbl_80339648.stream_buffers[i].state != 0 &&
                lbl_80339648.stream_buffers[i].info.instance_id ==
                    instance_id) {
                break;
            }
        }
    } while (i != lbl_80339648.buffer_count);

    return instance_id;
}

static inline u8 vsAllocateBuffer(void) {
    u8 i;

    for (i = 0; i < lbl_80339648.buffer_count; ++i) {
        if (lbl_80339648.stream_buffers[i].state != 0) {
            continue;
        }
        lbl_80339648.stream_buffers[i].state = 1;
        lbl_80339648.stream_buffers[i].last_position = 0;
        return i;
    }

    return 0xFF;
}

static inline void vsFreeBuffer(int buffer_index_wide) { u8 buffer_index = (u8)buffer_index_wide; /* skies: narrowed on entry, as on PowerPC */
    lbl_80339648.stream_buffers[buffer_index].state = 0;
    lbl_80339648
        .voices[lbl_80339648.stream_buffers[buffer_index].voice] = 0xFF;
}

u32 fn_8027ADD8(int voice_wide) { u8 voice = (u8)voice_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 buffer_index;
    u8 i;
    skies_size_t address;

    for (i = 0; i < lbl_80339648.buffer_count; ++i) {
        if (lbl_80339648.stream_buffers[i].state != 0 &&
            lbl_80339648.stream_buffers[i].voice == voice) {
            vsFreeBuffer(i);
        }
    }

    buffer_index = lbl_80339648.voices[voice] = vsAllocateBuffer();
    if (buffer_index != 0xFF) {
        address = fn_80284F94(lbl_80339648.voices[voice], 0);
        fn_80283AB4(voice, (void*)(__INTPTR_TYPE__)address,
                    lbl_80339648.buffer_length);
        lbl_80339648.stream_buffers[buffer_index].info.sample_id =
            fn_80283AFC(voice);
        lbl_80339648.stream_buffers[buffer_index].info.instance_id =
            vsNewInstanceID();
        lbl_80339648.stream_buffers[buffer_index].sample_type =
            fn_80283AE8(voice);
        lbl_80339648.stream_buffers[buffer_index].voice = voice;
        if (lbl_80339648.callback != 0) {
            lbl_80339648.callback(
                0, &lbl_80339648.stream_buffers[buffer_index].info);
            return (lbl_80339648.stream_buffers[buffer_index]
                        .info.instance_id
                    << 8) |
                   voice;
        }
        fn_80283AB4(voice, 0, 0);
    } else {
        fn_80283AB4(voice, 0, 0);
    }

    return (u32)-1;
}
