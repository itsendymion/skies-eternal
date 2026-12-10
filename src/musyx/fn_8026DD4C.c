typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern u32 fn_80266878(u32 sequenceId);
extern void fn_8028161C(int controller, int channel, int sequence, int value);

int fn_8026DD4C(u32 sequenceId, int channel_wide, int controller_wide, int value_wide)
{ u8 channel = (u8)channel_wide; u8 controller = (u8)controller_wide; u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    int result = 0;

    fn_80285544();
    sequenceId = fn_80266878(sequenceId);
    if (sequenceId != 0xFFFFFFFF) {
        fn_8028161C(controller, channel, sequenceId, value);
        result = 1;
    }
    fn_8028550C();

    return result;
}
