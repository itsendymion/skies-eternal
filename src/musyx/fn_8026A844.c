typedef unsigned char u8;
typedef unsigned int u32;

extern u32 lbl_8032B148[];

void fn_8026A844(u32 arg0, u32 arg1, u32 arg2) {
    u32 slot = arg1 & 0xff;
    u32 offset;
    u32 *row;

    if (slot == 0xff) {
        arg1 = 8;
    }

    row = &lbl_8032B148[((u8)arg1) << 4];
    offset = ((u8)arg2) << 2;
    *(u32 *)((char *)row + offset) = (((arg0 << 3) * 0x600) / 240);
}
