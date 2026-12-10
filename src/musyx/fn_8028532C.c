typedef unsigned short u16;
typedef unsigned int u32;

typedef struct Fn8028532CRecord {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    void *field_0C;
    u32 field_10;
    u32 field_14;
    void *field_18;
    u32 field_1C;
    u32 field_20;
    u16 field_24;
    u16 field_26;
    void (*field_28)(void);
    void (*field_2C)(void);
    u32 field_30;
    u32 field_34;
} Fn8028532CRecord;

extern char lbl_802FE3A0[];
extern Fn8028532CRecord lbl_80342B80;
extern char lbl_80342BE0[];
extern u16 lbl_803469F0;
extern volatile u32 lbl_80347DF0;

extern void fn_80243E44(void);
extern void fn_80243FA0(Fn8028532CRecord *arg0);
extern void fn_8028516C(void);
extern void fn_8028517C(void);
extern void fn_8028550C(void);
extern void fn_80285544(void);

int fn_8028532C(void) {
    Fn8028532CRecord *record = &lbl_80342B80;
    u32 zero = 0;

    record->field_0C = lbl_802FE3A0;
    record->field_10 = lbl_803469F0;
    record->field_14 = zero;
    record->field_18 = lbl_80342BE0;
    record->field_1C = 0x2000;
    record->field_20 = zero;
    record->field_24 = 0x10;
    record->field_26 = 0x30;
    record->field_28 = fn_8028516C;
    record->field_2C = fn_8028517C;
    record->field_30 = zero;
    record->field_34 = zero;
    record->field_04 = zero;

    fn_80243E44();
    fn_80243FA0(record);
    lbl_80347DF0 = zero;
    fn_8028550C();
    while (lbl_80347DF0 == 0) {
    }
    fn_80285544();
    return 1;
}
