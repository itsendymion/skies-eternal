typedef unsigned char u8;
typedef unsigned int u32;

extern u8 lbl_803395C8[][16];
extern u8 lbl_80339588[];

void fn_8027A2F8(void)
{
    u32 set;
    u32 channel;

    for (set = 0; set < 8; ++set) {
        for (channel = 0; channel < 16; ++channel) {
            lbl_803395C8[set][channel] = 0xFF;
        }
    }

    for (channel = 0; channel < 64; ++channel) {
        lbl_80339588[channel] = 0xFF;
    }
}
