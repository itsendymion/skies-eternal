#ifndef SKIESREBUILT_MUSYX_OSCACHE_H
#define SKIESREBUILT_MUSYX_OSCACHE_H

/* Minimal project-authored declarations used by the MusyX runtime source. */
void DCInvalidateRange(void* address, unsigned int size);
void DCFlushRange(void* address, unsigned int size);
void DCFlushRangeNoSync(void* address, unsigned int size);
void DCStoreRangeNoSync(void* address, unsigned int size);

#endif
