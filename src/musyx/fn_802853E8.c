extern void fn_80243F50(void);
extern unsigned int fn_80243F90(void);
extern void fn_80243F08(void);

int fn_802853E8(void) {
    fn_80243F50();
    while (fn_80243F90() != 0) {
    }
    fn_80243F08();
    return 1;
}
