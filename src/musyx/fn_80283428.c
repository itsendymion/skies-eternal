typedef unsigned char u8;
typedef unsigned int u32;

extern u32 fn_8026A888(u8 *arg0);

void fn_80283428(u32 *arg0, u8 *arg1) {
    u32 scale = fn_8026A888(arg1);

    *arg0 = (((*arg0 << 16) / scale) * 1000) >> 5;
}
