typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32;

typedef struct EffectTableEntry {
    u16 id;
    u16 macro_id;
    u8 max_voices;
    u8 priority;
    u8 volume;
    u8 panning;
    u8 key;
    u8 voice_group;
} EffectTableEntry;

s32 fn_80273AB8(void *left, void *right)
{
    return ((EffectTableEntry *)left)->id
           - ((EffectTableEntry *)right)->id;
}
