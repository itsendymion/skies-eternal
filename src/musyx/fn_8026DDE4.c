typedef unsigned int u32;

extern u32 fn_80278E4C(u32 public_id);

u32 fn_8026DDE4(u32 arg0) {
    if (fn_80278E4C(arg0) == 0xffffffffU) {
        return 0xFFFFFFFFU;
    }
    return arg0;
}
