typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct AdsrVars AdsrVars;

extern u32 fn_8027AB00(AdsrVars* adsr, u16* adsr_start, u16* adsr_delta);

u32 fn_8027AC98(AdsrVars* adsr, u16* adsr_start, u16* adsr_delta) {
    u8 i;

    for (i = 0; i < 15; ++i) {
        if (fn_8027AB00(adsr, adsr_start, adsr_delta)) {
            return 1;
        }
    }

    return 0;
}
