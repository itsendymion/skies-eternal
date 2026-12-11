/*
 * FieldMessageQueue: the record at field_message_queue.
 * The field message queue's descriptor: the record array, the pending range, capacity, write, pending and end
 *
 * One type for the views the decomp's functions each declared of it (decision 0035, points 5 and
 * 7: each view was cast onto field_message_queue itself). A member named for its offset is not understood
 * yet; a name without one is what the views called it. Offsets are the host's.
 */

#ifndef SKIES_FIELD_MESSAGE_QUEUE_H
#define SKIES_FIELD_MESSAGE_QUEUE_H

typedef struct FieldMessageQueue {
    void *records;
    unsigned int value_04_08;
    short value_08_0C;
    short count_0A;
    short value_0C;
    short value_0E;
    unsigned char tail_14[0x4];
} FieldMessageQueue;

_Static_assert(__builtin_offsetof(FieldMessageQueue, records) == 0x0, "field_message_queue +0x0");
_Static_assert(__builtin_offsetof(FieldMessageQueue, value_04_08) == 0x8, "field_message_queue +0x8");
_Static_assert(__builtin_offsetof(FieldMessageQueue, value_08_0C) == 0xC, "field_message_queue +0xC");
_Static_assert(__builtin_offsetof(FieldMessageQueue, count_0A) == 0xE, "field_message_queue +0xE");
_Static_assert(__builtin_offsetof(FieldMessageQueue, value_0C) == 0x10, "field_message_queue +0x10");
_Static_assert(__builtin_offsetof(FieldMessageQueue, value_0E) == 0x12, "field_message_queue +0x12");

#endif
