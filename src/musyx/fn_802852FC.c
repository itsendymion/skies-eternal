typedef unsigned char u8;

extern u8 *lbl_80347E04;
extern u8 lbl_80347E08;

u8 *fn_802852FC(void) {
    return lbl_80347E04 + (((u8)((lbl_80347E08 + 2) % 4)) * 0x280);
}
