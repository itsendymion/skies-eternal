typedef unsigned int u32;

extern u32 OSGetTick(void);
extern u32 lbl_80347DF4;

u32 fn_80285490(void) {
    return ((OSGetTick() - lbl_80347DF4) * 8) /
           ((SKIES_BUS_CLOCK >> 2) / 125000);
}
