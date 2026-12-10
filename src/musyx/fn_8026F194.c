typedef unsigned char u8;
typedef unsigned int u32;

extern u32 lbl_80347CAC;

void fn_8026F194(u8 *arg0, u8 *arg1) {
    u32 flags = lbl_80347CAC;

    if (flags & 1) {
        *arg0 = 0x40;
        *arg1 = 0;
        return;
    }

    if (!(flags & 2)) {
        *arg1 = 0;
    }
}
