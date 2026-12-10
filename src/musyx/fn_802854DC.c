extern unsigned int OSDisableInterrupts(void);
extern unsigned int lbl_80347DE8;
extern unsigned short lbl_80347DEC;

void fn_802854DC(void) {
    lbl_80347DE8 = OSDisableInterrupts();
    lbl_80347DEC = 1;
}
