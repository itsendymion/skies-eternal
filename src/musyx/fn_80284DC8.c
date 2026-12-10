typedef unsigned int u32;

typedef struct Fn80284DC8Entry {
    struct Fn80284DC8Entry *next;
    u32 field_04;
    u32 field_08;
    u32 field_0c;
} Fn80284DC8Entry;

extern Fn80284DC8Entry lbl_80342780[64];
extern Fn80284DC8Entry *lbl_80347DC8;
extern Fn80284DC8Entry *lbl_80347DCC;
extern Fn80284DC8Entry *lbl_80347DD0;
extern u32 lbl_80347DDC;
extern u32 lbl_80347DE4;

void fn_80284DC8(void) {
    u32 i;

    lbl_80347DD0 = 0;
    lbl_80347DCC = 0;
    lbl_80347DC8 = lbl_80342780;

    for (i = 1; i < 64; i++) {
        lbl_80342780[i - 1].next = &lbl_80342780[i];
    }

    lbl_80342780[i - 1].next = 0;
    lbl_80347DDC = lbl_80347DE4;
}
