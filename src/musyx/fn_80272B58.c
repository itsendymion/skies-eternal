/*
 * Override for src/matching/fn_80272B58.c (MusyX dataRemoveSDir: unregister a sample directory).
 * The sample directory is the bank's own table of 0x20-byte entries (swapped to host
 * order at load, src/formats/musyx_data.c). Retail declares the entry's address
 * field `void *`, which makes an entry 0x28 bytes on a 64-bit host; the field holds
 * the sample's ARAM address, so it is a u32 here and entries keep their disc size.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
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

extern void fn_80285544(void);
extern void fn_8028550C(void);

MusyxU32 fn_80272B58(MusyxSampleDirectoryEntry *entries)
{
    MusyxS32 directoryIndex;
    MusyxS32 searchDirectory;
    MusyxS32 moveIndex;
    MusyxS32 sampleIndex;
    MusyxSampleDirectoryEntry *entry;

    directoryIndex = 0;
    for (; directoryIndex < lbl_80347D12 &&
           lbl_80333430[directoryIndex].entries != entries;
         ++directoryIndex) {
    }

    if (directoryIndex != lbl_80347D12) {
        fn_80285544();

        for (entry = entries; entry->id != 0xFFFF; ++entry) {
            if (entry->referenceCount != 0xFFFF &&
                entry->referenceCount != 0) {
                break;
            }
        }

        if (entry->id == 0xFFFF) {
            for (entry = entries; entry->id != 0xFFFF;
                 ++entry) {
                if (entry->referenceCount != 0xFFFF) {
                    for (searchDirectory = 0;
                         searchDirectory < lbl_80347D12;
                         ++searchDirectory) {
                        if (lbl_80333430[searchDirectory]
                                .entries == entries) {
                            continue;
                        }
                        for (sampleIndex = 0;
                             sampleIndex <
                                 lbl_80333430[searchDirectory]
                                     .sampleCount;
                             ++sampleIndex) {
                            if (entry->id ==
                                    lbl_80333430
                                        [searchDirectory]
                                            .entries[sampleIndex]
                                            .id &&
                                lbl_80333430
                                        [searchDirectory]
                                            .entries[sampleIndex]
                                            .referenceCount ==
                                    0xFFFF) {
                                lbl_80333430
                                    [searchDirectory]
                                        .entries[sampleIndex]
                                        .referenceCount = 0;
                                break;
                            }
                        }

                        if (sampleIndex !=
                            lbl_80333430[searchDirectory]
                                .sampleCount) {
                            break;
                        }
                    }
                }
            }

            for (entry = entries; entry->id != 0xFFFF;
                 ++entry) {
                entry->referenceCount = 0;
            }

            for (moveIndex = directoryIndex + 1;
                 moveIndex < lbl_80347D12; ++moveIndex) {
                lbl_80333430[moveIndex - 1] =
                    lbl_80333430[moveIndex];
            }

            --lbl_80347D12;
            fn_8028550C();
            return 1;
        }

        fn_8028550C();
    }
    return 0;
}
