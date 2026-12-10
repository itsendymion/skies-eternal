typedef unsigned short u16;
typedef int s32;

typedef struct LayerTableEntry {
    void *data;
    u16 id;
    u16 entry_count;
    u16 reference_count;
    u16 reserved;
} LayerTableEntry;

s32 fn_80273A2C(void *left, void *right)
{
    return ((LayerTableEntry *)left)->id - ((LayerTableEntry *)right)->id;
}
