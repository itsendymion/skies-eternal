typedef unsigned char u8;

typedef struct Record {
    u8 pad_00[0x2D];
    u8 value_2D;
    u8 pad_2E[2];
} Record;

extern u8 lbl_80347C80;
extern Record lbl_8032B59C[];

void fn_8026D4DC(int index_wide, int value_wide) { u8 index = (u8)index_wide; u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (lbl_80347C80 != 0) {
        lbl_8032B59C[index].value_2D = value;
    }
}
