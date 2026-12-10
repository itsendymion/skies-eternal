/*
 * Override for src/matching/fn_80272EF8.c (MusyX: release a sample, freeing its ARAM when unused).
 * The sample directory is the bank's own table of 0x20-byte entries (swapped to host
 * order at load, src/formats/musyx_data.c). Retail declares the entry's address
 * field `void *`, which makes an entry 0x28 bytes on a 64-bit host; the field holds
 * the sample's ARAM address, so it is a u32 here and entries keep their disc size.
 * Passes the ARAM address on as the pointer-typed value fn_80284340 takes.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#include "musyx_synth_voice_types.h"

typedef struct MusyxSampleHeader {
    MusyxU32 info;
    MusyxU32 length;
    MusyxU32 loopOffset;
    MusyxU32 loopLength;
} MusyxSampleHeader;

typedef struct MusyxSampleDirectoryEntry {
    MusyxU16 id;
    MusyxU16 referenceCount;
    MusyxU32 offset;
    MusyxU32 address; /* the sample's ARAM address once uploaded */
    MusyxSampleHeader header;
    MusyxU32 extraData;
} MusyxSampleDirectoryEntry;

_Static_assert(sizeof(MusyxSampleDirectoryEntry) == 0x20, "sample directory entries keep their disc size");

typedef struct MusyxSampleDirectory {
    MusyxSampleDirectoryEntry *entries;
    void *base;
    MusyxU16 sampleCount;
    MusyxU16 reserved;
} MusyxSampleDirectory;

extern MusyxSampleDirectory lbl_80333430[128];
extern MusyxU16 lbl_80347D12;

extern void fn_80284340(MusyxSampleHeader *header,
                        void *address);

MusyxU32 fn_80272EF8(int sampleId_wide)
{
    MusyxU16 sampleId = (MusyxU16)sampleId_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU32 directoryIndex;
    MusyxSampleDirectoryEntry *sample;

    for (directoryIndex = 0;
         directoryIndex < lbl_80347D12;
         ++directoryIndex) {
        for (sample = lbl_80333430[directoryIndex].entries;
             sample->id != 0xFFFF; ++sample) {
            if (sample->id == sampleId &&
                sample->referenceCount != 0xFFFF) {
                --sample->referenceCount;

                if (sample->referenceCount == 0) {
                    fn_80284340(&sample->header,
                                (void *)(__UINTPTR_TYPE__)sample->address);
                }
                return 1;
            }
        }
    }
    return 0;
}
