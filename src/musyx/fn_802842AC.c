typedef unsigned int u32;

typedef struct Fn802842ACPacketData {
    u32 unk0;
    u32 packed;
} Fn802842ACPacketData;

typedef struct Fn802842ACPacket {
    Fn802842ACPacketData *data;
} Fn802842ACPacket;

extern void *fn_802849F4(void *arg0, u32 arg1);

static inline u32 rounded_divide_by_7(u32 value) {
    return (value + 13) / 7;
}

void fn_802842AC(Fn802842ACPacket *arg0, void **arg1) {
    u32 packed = arg0->data->packed;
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

    *arg1 = fn_802849F4(*arg1, value);
}
