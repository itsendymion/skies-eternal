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
extern u32 lbl_80347DE0;

u8 fn_80284E8C(u32 length)
{
    StreamBuffer *buffer;
    StreamBuffer *selected;
    StreamBuffer *previous;
    u32 minimum_length;

    length = (length + 31) & ~31;
    previous = selected = 0;
    minimum_length = -1;

    for (buffer = lbl_80347DCC; buffer != 0; buffer = buffer->next) {
        if (buffer->allocated_length == length) {
            selected = buffer;
            break;
        }

        if (buffer->allocated_length > length && minimum_length > buffer->allocated_length) {
            selected = buffer;
            minimum_length = buffer->allocated_length;
        }
        previous = buffer;
    }

    if (selected == 0) {
        if (lbl_80347DC8 != 0 && lbl_80347DDC - length >= lbl_80347DE0) {
            selected = lbl_80347DC8;
            lbl_80347DC8 = selected->next;
            selected->allocated_length = length;
            selected->length = length;
            lbl_80347DDC -= length;
            selected->audio_address = lbl_80347DDC;
            selected->next = lbl_80347DD0;
            lbl_80347DD0 = selected;
        }
    } else {
        if (previous != 0) {
            previous->next = selected->next;
        } else {
            lbl_80347DCC = selected->next;
        }

        selected->length = length;
        selected->next = lbl_80347DD0;
        lbl_80347DD0 = selected;
    }

    if (selected == 0) {
        return 0xFF;
    }

    return selected - lbl_80342780;
}
