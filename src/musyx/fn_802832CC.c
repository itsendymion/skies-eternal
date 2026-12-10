typedef unsigned int u32;

extern u32 lbl_803469D8;

u32 fn_802832CC(void) {
    u32 multiplier = 0xA8351D63;
    u32 value = lbl_803469D8;

    multiplier = value * multiplier;
    lbl_803469D8 = multiplier;
    return (multiplier >> 6) & 0xffff;
}
