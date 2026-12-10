typedef unsigned int u32;

extern u32 lbl_8033BA78[];

void fn_802815F8(u32 arg0, u32 arg1, u32 arg2) {
    u32 *row = (u32 *)((char *)lbl_8033BA78 /* skies: pointer sum */ + ((arg1 & 0xff) << 6));
    u32 column = arg0 & 0xff;

    row[column] |= arg2;
}
