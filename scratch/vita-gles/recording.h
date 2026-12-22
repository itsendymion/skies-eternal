/* A recorded frame (aurora-record.patch): the stream and the memory it reads. */
#ifndef GXR_RECORDING_H
#define GXR_RECORDING_H
#include "gxr.h"

int recording_open(const char *path);   /* 0 when it cannot be read */
void recording_rewind(void);
int recording_next_frame(void);         /* plays to the end of the next frame; its number, or 0 at the end */
void recording_replay(void);              /* plays the last frame played once more */
void recording_close(void);
#endif
