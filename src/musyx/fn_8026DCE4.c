typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern void fn_80267CC8(int volume, int time, u32 sequenceId, int mode);

void fn_8026DCE4(int volume_wide, int time_wide, u32 sequenceId, int mode_wide)
{ u8 volume = (u8)volume_wide; u16 time = (u16)time_wide; u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    fn_80285544();
    fn_80267CC8(volume, time, sequenceId, mode);
    fn_8028550C();
}
