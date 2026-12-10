extern unsigned int OSDisableInterrupts(void);
extern unsigned int lbl_80347DE8;
extern volatile unsigned short lbl_80347DEC;

void fn_80285544(void) {
    if (lbl_80347DEC++ == 0) {
        lbl_80347DE8 = OSDisableInterrupts();
    }
}
