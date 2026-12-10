typedef unsigned int u32;

typedef struct Fn80284340Packet {
    u32 unk0;
    u32 packed;
} Fn80284340Packet;

extern void fn_80284DB0(void *arg0, u32 arg1);

static inline u32 rounded_divide_by_7(u32 value) {
    return (value + 13) / 7;
}

void fn_80284340(Fn80284340Packet *arg0, void *arg1) {
    u32 packed = arg0->packed;
    int mode = packed >> 24;
    u32 value = packed & 0x00FFFFFF;

    switch (mode) {
    case 0:
    case 1:
    case 4:
    case 5:
        value = rounded_divide_by_7(value) * 4;
        value &= ~7U;
        break;
    case 2:
        value = value << 1;
        break;
    }

    fn_80284DB0(arg1, value);
}
