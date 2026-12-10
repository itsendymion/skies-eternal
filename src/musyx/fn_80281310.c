/*
 * Override for src/matching/fn_80281310.c (MusyX s3dInit): declares the emitter,
 * listener, room and door list roots (lbl_80347DB0, lbl_80347DAC, lbl_80347DA8,
 * lbl_80347DA4) as the pointers they are. Retail declares them u32; on the host each
 * holds an 8-byte pointer, so clearing a u32 left the upper half of the root.
 * Port rule: preserve retail ABI and data assumptions (see docs/override-changes.md).
 *
 * Empties the four 3D sound lists, resets the studio allocation (none used, base 1,
 * at most 3) and the call counter, and takes the max-voices mode from flag bit 1.
 */

typedef unsigned char u8;
typedef unsigned int u32;

extern u8 lbl_80347D9B;
extern u8 lbl_80347D9C;
extern u8 lbl_80347D9D;
extern u32 lbl_80347DA0;
extern void *lbl_80347DA4;
extern void *lbl_80347DA8;
extern void *lbl_80347DAC;
extern void *lbl_80347DB0;
extern u8 lbl_80347DB4;

void fn_80281310(u32 value) {
    lbl_80347DB0 = 0;
    lbl_80347DAC = 0;
    lbl_80347DA8 = 0;
    lbl_80347DA4 = 0;
    lbl_80347DA0 = 0;
    lbl_80347D9D = 1;
    lbl_80347D9C = 3;
    lbl_80347DB4 = 0;
    lbl_80347D9B = (value >> 1) & 1;
}
