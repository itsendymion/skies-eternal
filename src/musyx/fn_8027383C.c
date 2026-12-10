/*
 * Override for src/matching/fn_8027383C.c (MusyX: look up a sample's playback info).
 * The sample directory is the bank's own table of 0x20-byte entries (swapped to host
 * order at load, src/formats/musyx_data.c). Retail declares the entry's address
 * field `void *`, which makes an entry 0x28 bytes on a 64-bit host; the field holds
 * the sample's ARAM address, so it is a u32 here and entries keep their disc size.
 * The extra (ADPCM) data is reached through a host pointer from the directory
 * (retail adds the offset to the entries' address as a u32); the ARAM address goes
 * out zero-extended in the info's pointer-typed field.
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

typedef struct MusyxSampleInfo {
    MusyxU32 info;
    void *address;
    void *extraData;
    MusyxU32 offset;
    MusyxU32 length;
    MusyxU32 loop;
    MusyxU32 loopLength;
    MusyxU8 compressionType;
} MusyxSampleInfo;

extern MusyxSampleDirectory lbl_80333430[128];
extern MusyxSampleDirectoryEntry lbl_80338630;
extern MusyxSampleHeader *lbl_80347CEC;
extern MusyxSampleDirectoryEntry *lbl_80347CF0;
extern MusyxU16 lbl_80347D12;

extern MusyxS32 fn_8027382C(void *first, void *second);
extern void *fn_80283374(void *key, void *base,
                         MusyxU16 count, MusyxU32 size,
                         MusyxS32 (*compare)(void *, void *));

MusyxS32 fn_8027383C(int sampleId_wide,
                     MusyxSampleInfo *sample)
{
    MusyxU16 sampleId = (MusyxU16)sampleId_wide; /* skies: narrowed on entry, as on PowerPC */
    MusyxS32 index;

    lbl_80338630.id = sampleId;

    for (index = 0; index < lbl_80347D12; ++index) {
        if ((lbl_80347CF0 =
                 fn_80283374(
                     &lbl_80338630,
                     lbl_80333430[index].entries,
                     lbl_80333430[index].sampleCount,
                     sizeof(MusyxSampleDirectoryEntry),
                     fn_8027382C)) != 0) {
            if (lbl_80347CF0->referenceCount != 0xFFFF) {
                lbl_80347CEC = &lbl_80347CF0->header;
                sample->info = lbl_80347CEC->info;
                sample->address = (void *)(__UINTPTR_TYPE__)lbl_80347CF0->address;
                sample->offset = 0;
                sample->loop = lbl_80347CEC->loopOffset;
                sample->length =
                    lbl_80347CEC->length & 0xFFFFFF;
                sample->loopLength =
                    lbl_80347CEC->loopLength;
                sample->compressionType =
                    lbl_80347CEC->length >> 24;

                if (lbl_80347CF0->extraData != 0) {
                    sample->extraData =
                        (MusyxU8 *)lbl_80333430[index].entries +
                        lbl_80347CF0->extraData;
                }
                return 0;
            }
        }
    }

    return -1;
}
