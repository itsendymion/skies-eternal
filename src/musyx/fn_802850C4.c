typedef unsigned char u8;
typedef unsigned int u32;

extern volatile u32 lbl_80347DF4;
extern volatile u32 lbl_80347DF8;
extern volatile u32 lbl_80347DFC;
extern volatile u32 lbl_80347E00;
extern void *lbl_80347E04;
extern u8 lbl_80347E08;
extern void (*lbl_80347E0C)(void);

extern void fn_802416E4(u32 address, u32 length);
extern u32 OSGetTick(void);
extern void OSEnableInterrupts(void);
extern void OSDisableInterrupts(void);

#define CACHED_TO_PHYSICAL(address) ((u32)(__UINTPTR_TYPE__)(address) - 0x80000000)

void fn_802850C4(void)
{
    lbl_80347E08 = (lbl_80347E08 + 1) % 4;
    fn_802416E4(CACHED_TO_PHYSICAL(lbl_80347E04) + (lbl_80347E08 * 0x280), 0x280);
    lbl_80347DF4 = OSGetTick();

    if (lbl_80347E00 != 0) {
        if (lbl_80347DF8 == 0) {
            lbl_80347DF8 = 1;
            OSEnableInterrupts();
            lbl_80347E0C();
            OSDisableInterrupts();
            lbl_80347DF8 = 0;
        }
    } else {
        lbl_80347DFC = 1;
    }
}
