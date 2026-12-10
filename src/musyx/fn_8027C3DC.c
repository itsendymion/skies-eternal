typedef unsigned int u32;

extern void *lbl_80347D80;
extern void *memset(void *destination, int value, u32 size);
extern void DCFlushRangeNoSync(void *address, u32 size);

void fn_8027C3DC(void) {
    memset(lbl_80347D80, 0, 0x100);
    DCFlushRangeNoSync(lbl_80347D80, 0x100);
}
