typedef unsigned char u8;
typedef unsigned int u32;

extern u8 lbl_8033FF78[];
extern u8 lbl_80342178[];

u8 *fn_802820FC(u32 arg0, u32 arg1) {
    u8 row = arg1;
    u8 column = arg0;
    u8 *ptr = lbl_8033FF78 + (row << 4) + column;

    if (row != 0xff) {
        return ptr;
    }

    return lbl_80342178 + column;
}
