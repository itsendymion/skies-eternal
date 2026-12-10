typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern u16 lbl_8032B048[][16];

u16 fn_8026DDC8(u32 group, u32 entry) {
    return lbl_8032B048[(u8)group][(u8)entry];
}
