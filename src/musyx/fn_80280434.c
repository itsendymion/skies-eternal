/*
 * Override for src/matching/fn_80280434.c (MusyX s3dKillAllEmitter): reads the
 * emitters through a struct with the host layout of MusyX's SND_EMITTER. Retail reads
 * the flags at +0x10 and the voice id at +0x3C; emitters are linked and filled by
 * MusyX's host-compiled snd3d code, where pointers are 8 bytes and those members sit
 * at +0x20 and +0x4C.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * With sound active, unlinks every emitter flagged 0x10000 from the emitter list
 * (lbl_80347DB0) under the audio lock, clears its upper flags and keys off its voice
 * if it has one (fn_8026CED0).
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;

/* MusyX SND_EMITTER (third_party/musyx-154/include/musyx/musyx.h), host layout. */
typedef struct Fn80280434Node {
    struct Fn80280434Node *next;
    struct Fn80280434Node *previous;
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
} Fn80280434Node;

_Static_assert(__builtin_offsetof(Fn80280434Node, flags) == 0x20, "SND_EMITTER.flags");
_Static_assert(__builtin_offsetof(Fn80280434Node, voice_id) == 0x4C, "SND_EMITTER.vid");
_Static_assert(sizeof(Fn80280434Node) == 0x60, "SND_EMITTER");

extern u8 lbl_80347C80;
extern Fn80280434Node *lbl_80347DB0;

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern u32 fn_8026CED0(u32 voice_id);

void fn_80280434(void)
{
    Fn80280434Node *node;

    node = lbl_80347DB0;
    while (node != 0) {
        Fn80280434Node *next = node->next;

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

        node = next;
    }
}
