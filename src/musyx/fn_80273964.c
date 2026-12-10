typedef unsigned short u16;
typedef int s32;

typedef struct DataTableEntry {
    void *data;
    u16 id;
    u16 reference_count;
} DataTableEntry;

s32 fn_80273964(void *left, void *right)
{
    return ((DataTableEntry *)left)->id - ((DataTableEntry *)right)->id;
}
