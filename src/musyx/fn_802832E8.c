typedef signed short s16;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern u8 lbl_802FDB90[];

s16 fn_802832E8(u32 arg0) {
    u32 index = arg0 & 0xfff;
    u32 offset;

    if (index < 0x400) {
        offset = ((u16)index) << 1;
        return *(s16 *)(lbl_802FDB90 + offset);
    }

    if (index < 0x800) {
        offset = (0x3ff - (index & 0x3ff)) << 1;
        return *(s16 *)(lbl_802FDB90 + offset);
    }

    if (index < 0xc00) {
        offset = (index & 0x3ff) << 1;
        return (s16)-*(s16 *)(lbl_802FDB90 + offset);
    }

    offset = (0x3ff - (index & 0x3ff)) << 1;
    return (s16)-*(s16 *)(lbl_802FDB90 + offset);
}
