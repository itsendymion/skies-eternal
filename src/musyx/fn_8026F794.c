typedef unsigned int u32;

u32 fn_8026F794(u32 arg0, u32 arg1) {
    u32 value;

    if (arg1 & 1) {
        value = (((arg0 + 13) / 7) * 4) & ~7;
        return (value + 31) & ~31;
    } else {
        value = arg0 * 2;
        return (value + 31) & ~31;
    }
}
