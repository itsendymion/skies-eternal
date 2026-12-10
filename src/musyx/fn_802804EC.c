/*
 * Override for src/matching/fn_802804EC.c (MusyX s3dKillEmitterByFXID): reads the
 * emitters through a struct with the host layout of MusyX's SND_EMITTER. Retail reads
 * the previous link at +0x4, the flags at +0x10, the voice id at +0x3C and the effect
 * id at +0x44; emitters are linked and filled by MusyX's host-compiled snd3d code,
 * where pointers are 8 bytes and those members sit at +0x8, +0x20, +0x4C and +0x54.
 * The effect table (10-byte FX_TAB records from the sound bank) keeps its layout.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * For each emitter whose effect id is among the `count` table entries' ids: with sound
 * active, unlinks it from the emitter list (lbl_80347DB0) under the audio lock if it
 * is flagged 0x10000, clears its upper flags and keys off its voice (fn_8026CED0).
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;

/* MusyX SND_EMITTER (third_party/musyx-154/include/musyx/musyx.h), host layout. */
typedef struct Emitter {
    struct Emitter *next;
    struct Emitter *previous;
    void *room;
    void *parameter_info;
    u32 flags;
    f32 position[3];
    f32 direction[3];
    f32 max_distance;
    f32 max_volume;
    f32 min_volume;
    f32 volume_push;
    u32 voice_id;
    u32 group;
    u16 fx_id;
    u8 studio;
    u8 max_voices;
    u16 volume_level_count;
    f32 fade;
} Emitter;

_Static_assert(__builtin_offsetof(Emitter, flags) == 0x20, "SND_EMITTER.flags");
_Static_assert(__builtin_offsetof(Emitter, voice_id) == 0x4C, "SND_EMITTER.vid");
_Static_assert(__builtin_offsetof(Emitter, fx_id) == 0x54, "SND_EMITTER.fxid");
_Static_assert(sizeof(Emitter) == 0x60, "SND_EMITTER");

extern u8 lbl_80347C80;
extern Emitter *lbl_80347DB0;

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern u32 fn_8026CED0(u32 voice_id);

void fn_802804EC(u16 *keys, u32 count)
{
    Emitter *node;

    node = lbl_80347DB0;
    while (node != 0) {
        u32 index;
        u16 *key = keys;
        Emitter *next = node->next;

        for (index = 0; index < count; ++index) {
            if (node->fx_id == *key) {
                if (lbl_80347C80 != 0) {
                    fn_80285544();
                    if ((node->flags & 0x10000) != 0) {
                        if (node->next != 0) {
                            node->next->previous = node->previous;
                        }

                        if (node->previous != 0) {
                            node->previous->next = node->next;
                        } else {
                            lbl_80347DB0 = node->next;
                        }

                        {
                            u32 flags = node->flags;
                            flags &= 0xFFFF;
                            node->flags = flags;
                        }
                        if (node->voice_id != 0xFFFFFFFF) {
                            fn_8026CED0(node->voice_id);
                        }
                    }
                    fn_8028550C();
                }
                break;
            }
            key = (u16 *)((u8 *)key + 0xA);
        }

        node = next;
    }
}
