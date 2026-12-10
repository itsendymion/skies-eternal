typedef signed short s16;
typedef unsigned short u16;

void fn_8027C758(u16 *step_out, u16 *current, int target_wide) { u16 target = (u16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 step = ((s16)target - (s16)*current) / 160;

    *step_out = step;
    *current = *current + (s16)*step_out * 160;
}
