typedef unsigned int u32;

extern volatile u32 lbl_80347DF8;
extern volatile u32 lbl_80347DFC;
extern volatile u32 lbl_80347E00;
extern void (*lbl_80347E0C)(void);

extern void OSEnableInterrupts(void);
extern void OSDisableInterrupts(void);

void fn_8028517C(void) {
    u32 value = 1;
    lbl_80347E00 = value;

    if (lbl_80347DFC != 0) {
        lbl_80347DFC = 0;
        if (lbl_80347DF8 == 0) {
            lbl_80347DF8 = value;
            OSEnableInterrupts();
            lbl_80347E0C();
            OSDisableInterrupts();
            lbl_80347DF8 = 0;
        }
    }
}
