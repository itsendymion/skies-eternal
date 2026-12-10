typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct SampleHeader {
    u32 info;
    u32 length;
    u32 loop_offset;
    u32 loop_length;
} SampleHeader;

typedef struct SampleDirectoryEntry {
    u16 id;
    u16 reference_count;
    u32 offset;
    void *address;
    SampleHeader header;
    u32 extra_data;
} SampleDirectoryEntry;

s32 fn_8027382C(void *left, void *right)
{
    return ((SampleDirectoryEntry *)left)->id
           - ((SampleDirectoryEntry *)right)->id;
}
