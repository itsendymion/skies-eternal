typedef unsigned char u8;
typedef unsigned int u32;

extern u8 lbl_8032B388[];
extern u8 lbl_80347C80;
extern u8 lbl_80347CB8;

extern int fn_802835CC(u32* arg0, u32 arg1, u32 arg2, u32 arg3);
extern void fn_8027B4D0(void);
extern void fn_80273B64(u32 arg0, u32 arg1);
extern void fn_8026A69C(void);
extern void fn_8026D5D4(u32 arg0, u32 arg1);
extern void fn_8026E2D4(void);
extern void fn_8027AD1C(void);
extern void fn_80281310(u32 arg0);

int fn_8028134C(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5) {
    u32 mode;
    int result;

    lbl_80347C80 = 0;

    if ((arg0 & 0xff) <= 0x40) {
        lbl_8032B388[0x210] = arg0;
    } else {
        lbl_8032B388[0x210] = 0x40;
    }

    if ((arg3 & 0xff) <= 8) {
        lbl_8032B388[0x213] = arg3;
    } else {
        lbl_8032B388[0x213] = 8;
    }

    mode = 0x7d00;
    lbl_8032B388[0x211] = arg1;
    lbl_8032B388[0x212] = arg2;

    result = fn_802835CC(&mode, lbl_8032B388[0x210], lbl_8032B388[0x213], arg4);
    if (result == 0) {
        u32 saved = lbl_8032B388[0x210];

        fn_8027B4D0();
        fn_80273B64(0, arg5);
        fn_8026A69C();
        lbl_80347CB8 = 0;
        fn_8026D5D4(0x7d00, saved);
        fn_8026E2D4();
        fn_8027AD1C();
        fn_80281310(arg4);
        lbl_80347C80 = 1;
        result = 0;
    }

    return result;
}
