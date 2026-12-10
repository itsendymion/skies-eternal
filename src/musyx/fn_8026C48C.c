typedef unsigned char u8;
typedef unsigned int u32;

typedef struct SynthQueue {
    struct SynthQueue *next;
    struct SynthQueue *previous;
    u8 voice;
    u8 jobTableIndex;
} SynthQueue;

typedef struct SynthVoice {
    SynthQueue lowPrecisionJob;
    SynthQueue zeroOffsetJob;
    SynthQueue eventJob;
} SynthVoice;

typedef struct SynthJobTable {
    SynthQueue *lowPrecision;
    SynthQueue *event;
    SynthQueue *zeroOffset;
} SynthJobTable;

extern SynthJobTable lbl_8032BBDC[];
extern u8 lbl_80347C81;

void fn_8026C48C(SynthVoice *voice, int jobType, u32 deltaTime)
{
    SynthQueue *newJob;
    SynthQueue **root;
    u8 jobTableIndex;
    SynthJobTable *jobTable;

    jobTableIndex = ((deltaTime / 256) + lbl_80347C81) & 0x1F;
    jobTable = &lbl_8032BBDC[jobTableIndex];

    switch (jobType) {
    case 0:
        newJob = &voice->lowPrecisionJob;
        if (newJob->jobTableIndex != 0xFF) {
            if (newJob->jobTableIndex == jobTableIndex) {
                return;
            }
            if (newJob->next != 0) {
                newJob->next->previous = newJob->previous;
            }
            if (newJob->previous != 0) {
                newJob->previous->next = newJob->next;
            } else {
                lbl_8032BBDC[newJob->jobTableIndex].lowPrecision = newJob->next;
            }
        }
        root = &jobTable->lowPrecision;
        break;
    case 1:
        newJob = &voice->zeroOffsetJob;
        if (newJob->jobTableIndex != 0xFF) {
            if (newJob->jobTableIndex == jobTableIndex) {
                return;
            }
            if (newJob->next != 0) {
                newJob->next->previous = newJob->previous;
            }
            if (newJob->previous != 0) {
                newJob->previous->next = newJob->next;
            } else {
                lbl_8032BBDC[newJob->jobTableIndex].zeroOffset = newJob->next;
            }
        }
        root = &jobTable->zeroOffset;
        break;
    case 2:
        newJob = &voice->eventJob;
        if (newJob->jobTableIndex != 0xFF) {
            return;
        }
        root = &jobTable->event;
        break;
    }

    newJob->jobTableIndex = jobTableIndex;
    if ((newJob->next = *root) != 0) {
        (*root)->previous = newJob;
    }
    newJob->previous = 0;
    *root = newJob;
}
