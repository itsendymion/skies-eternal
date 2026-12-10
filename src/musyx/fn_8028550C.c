extern void OSRestoreInterrupts(unsigned int interrupts);
extern unsigned int lbl_80347DE8;
extern unsigned short lbl_80347DEC;

void fn_8028550C(void) {
    if ((lbl_80347DEC = lbl_80347DEC - 1) == 0) {
        OSRestoreInterrupts(lbl_80347DE8);
    }
}
