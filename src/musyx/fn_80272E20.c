/*
 * Override for src/matching/fn_80272E20.c (MusyX: reference a sample, uploading it to ARAM on first use).
 * The sample directory is the bank's own table of 0x20-byte entries (swapped to host
 * order at load, src/formats/musyx_data.c). Retail declares the entry's address
 * field `void *`, which makes an entry 0x28 bytes on a 64-bit host; the field holds
 * the sample's ARAM address, so it is a u32 here and entries keep their disc size.
 * The upload source is computed as a host pointer into the sample data (retail adds
 * the offset to the base as an s32); the ARAM address the upload returns is kept as
 * the entry's u32.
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

extern void fn_802842AC(MusyxSampleHeader **header,
                        void **address);

MusyxU32 fn_80272E20(int sampleId_wide)
{
    MusyxU16 sampleId = (MusyxU16)sampleId_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxU32 directoryIndex;
    MusyxSampleHeader *header;
    MusyxSampleDirectoryEntry *entry;
    MusyxSampleDirectoryEntry *sample;

    entry = 0;
    sample = 0;
    for (directoryIndex = 0;
         directoryIndex < lbl_80347D12;
         ++directoryIndex) {
        for (entry = lbl_80333430[directoryIndex].entries;
             entry->id != 0xFFFF; ++entry) {
            if (entry->id == sampleId &&
                entry->referenceCount != 0xFFFF) {
                sample = entry;
                goto found;
            }
        }
    }
found:

    if (sample->referenceCount == 0) {
        void *address = (MusyxU8 *)lbl_80333430[directoryIndex].base + sample->offset;

        header = &sample->header;
        fn_802842AC(&header, &address);
        sample->address = (MusyxU32)(__UINTPTR_TYPE__)address;
    }

    ++sample->referenceCount;
    return 1;
}
