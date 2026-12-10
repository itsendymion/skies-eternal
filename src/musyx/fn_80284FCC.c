typedef unsigned char u8;
typedef unsigned int u32;

typedef struct StreamBuffer {
    struct StreamBuffer *next;
    u32 audio_address;
    u32 length;
    u32 allocated_length;
} StreamBuffer;

extern StreamBuffer lbl_80342780[64];
extern StreamBuffer *lbl_80347DC8;
extern StreamBuffer *lbl_80347DCC;
extern StreamBuffer *lbl_80347DD0;
extern u32 lbl_80347DDC;
extern u32 lbl_80347DE4;

void fn_80284FCC(int id_wide)
{ u8 id = (u8)id_wide; /* skies: narrowed on entry, as on PowerPC */
    StreamBuffer *freed_buffer;
    StreamBuffer *buffer;
    StreamBuffer *previous;
    StreamBuffer *next;
    u32 minimum_address;

    freed_buffer = &lbl_80342780[id];
    previous = 0;
    buffer = lbl_80347DD0;

    while (buffer != 0) {
        if (buffer == freed_buffer) {
            if (previous != 0) {
                previous->next = freed_buffer->next;
            } else {
                lbl_80347DD0 = freed_buffer->next;
            }
            break;
        } else {
            previous = buffer;
            buffer = buffer->next;
        }
    }

    if (freed_buffer->audio_address == lbl_80347DDC) {
        freed_buffer->next = lbl_80347DC8;
        lbl_80347DC8 = freed_buffer;
        minimum_address = -1;
        buffer = lbl_80347DD0;
        while (buffer != 0) {
            if (buffer->audio_address <= minimum_address) {
                minimum_address = buffer->audio_address;
            }
            buffer = buffer->next;
        }

        previous = 0;
        buffer = lbl_80347DCC;
        while (buffer != 0) {
            next = buffer->next;
            if (buffer->audio_address < minimum_address) {
                if (previous != 0) {
                    previous->next = buffer->next;
                } else {
                    lbl_80347DCC = buffer->next;
                }

                buffer->next = lbl_80347DC8;
                lbl_80347DC8 = buffer;
            }
            buffer = next;
        }

        lbl_80347DDC = minimum_address != -1 ? minimum_address : lbl_80347DE4;
        return;
    }

    freed_buffer->next = lbl_80347DCC;
    lbl_80347DCC = freed_buffer;
}
