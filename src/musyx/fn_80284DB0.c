typedef unsigned int u32;

extern u32 lbl_80347DE0;

void fn_80284DB0(void *arg0, u32 arg1) {
    (void)arg0;
    lbl_80347DE0 -= (arg1 + 0x1f) & ~0x1f;
}
