/*
 * Force-included into every decomp unit the port compiles.
 *
 * It supplies what CodeWarrior provided implicitly: its PowerPC intrinsics as host
 * code, and an empty __declspec for section placement. It also declares the hooks
 * the build-time transforms (tools/port/transforms.py, decision 0004) rewrite
 * hardware accesses into. Nothing here may depend on the decomp's own typedefs,
 * because units declare those themselves, often differently.
 */
#ifndef SKIES_PRELUDE_H
#define SKIES_PRELUDE_H

/* CodeWarrior section placement (`__declspec(section ".sdata2")`). The host linker
 * places data itself. clang-cl treats __declspec as a keyword; the macro wins. */
#define __declspec(x)

/* --- CodeWarrior PowerPC intrinsics -------------------------------------------- */

static inline int __cntlzw(unsigned int value) {
    return value == 0 ? 32 : __builtin_clz(value);
}

static inline unsigned int skies_rotl32(unsigned int value, int shift) {
    shift &= 31;
    return shift == 0 ? value : (value << shift) | (value >> (32 - shift));
}

/* PowerPC MASK(mb, me): bits mb..me set, bit 0 being the most significant. A
 * wrapping mask (mb > me) sets both ends. */
static inline unsigned int skies_ppc_mask(int mb, int me) {
    unsigned int begin = 0xFFFFFFFFu >> (mb & 31);
    unsigned int end = 0xFFFFFFFFu << (31 - (me & 31));
    return (mb & 31) <= (me & 31) ? (begin & end) : (begin | end);
}

static inline unsigned int __rlwinm(unsigned int value, int shift, int mb, int me) {
    return skies_rotl32(value, shift) & skies_ppc_mask(mb, me);
}

static inline unsigned int __rlwimi(unsigned int target, unsigned int value, int shift, int mb, int me) {
    unsigned int mask = skies_ppc_mask(mb, me);
    return (skies_rotl32(value, shift) & mask) | (target & ~mask);
}

static inline unsigned int __rlwnm(unsigned int value, int shift, int mb, int me) {
    return skies_rotl32(value, shift) & skies_ppc_mask(mb, me);
}

static inline double __fabs(double value) {
    return __builtin_fabs(value);
}

static inline double __fnabs(double value) {
    return -__builtin_fabs(value);
}

static inline int __abs(int value) {
    return value < 0 ? -value : value;
}

/* frsqrte is a hardware estimate. Callers refine it with Newton steps, so the exact
 * value seeds the same iteration; an exact model of the Gekko table can replace this
 * if a caller turns out to depend on the estimate's low bits. */
static inline double __frsqrte(double value) {
    return 1.0 / __builtin_sqrt(value);
}

static inline float __fres(float value) {
    return 1.0f / value;
}

static inline double __fsel(double test, double if_nonnegative, double if_negative) {
    return test >= 0.0 ? if_nonnegative : if_negative;
}

static inline unsigned short __lhbrx(const void *base, int offset) {
    return __builtin_bswap16(*(const unsigned short *)((const unsigned char *)base + offset));
}

static inline unsigned int __lwbrx(const void *base, int offset) {
    return __builtin_bswap32(*(const unsigned int *)((const unsigned char *)base + offset));
}

static inline void __sthbrx(unsigned short value, void *base, int offset) {
    *(unsigned short *)((unsigned char *)base + offset) = __builtin_bswap16(value);
}

static inline void __stwbrx(unsigned int value, void *base, int offset) {
    *(unsigned int *)((unsigned char *)base + offset) = __builtin_bswap32(value);
}

static inline void *__memcpy(void *dst, const void *src, __SIZE_TYPE__ size) {
    return __builtin_memcpy(dst, src, size);
}

/* Cache and ordering instructions have no host meaning. */
static inline void __sync(void) {}
static inline void __isync(void) {}
static inline void __eieio(void) {}
static inline void __dcbf(const void *base, int offset) { (void)base; (void)offset; }
static inline void __dcbst(const void *base, int offset) { (void)base; (void)offset; }
static inline void __dcbi(const void *base, int offset) { (void)base; (void)offset; }
static inline void __dcbt(const void *base, int offset) { (void)base; (void)offset; }

/* --- hooks for the build-time transforms --------------------------------------- */

/* `wgpipe`: stores to the GX write-gather pipe at 0xCC008000 (src/sdk/gx_draw.c). */
void skies_fifo_u8(unsigned char value);
void skies_fifo_u16(unsigned short value);
void skies_fifo_u32(unsigned int value);
void skies_fifo_f32(float value);

/* `layout`: a view of a retail-layout object keeps a guest address in each 4-byte
 * address slot (decisions 0008, 0014); reads go through skies_host_address and
 * stores through skies_guest_address (src/game/include/guest.h, src/formats/retail_data.c). */
unsigned int skies_guest_address(const void *host);
void *skies_host_address(unsigned int guest);

/* `busclock`: __OSBusClock at 0x800000F8. Aurora emulates low memory at
 * OSBaseAddress and stores the bus clock there in host byte order. */
extern __UINTPTR_TYPE__ OSBaseAddress;
#define SKIES_BUS_CLOCK (*(volatile unsigned int *)(OSBaseAddress + 0xF8))

/* --- C library calls with 32-bit sizes ------------------------------------------ */

/* Units declare these with the SDK's `u32` length (or call them unprototyped), but the
 * host functions take a 64-bit size_t. A 32-bit argument's upper register half is
 * unspecified on x86-64 and arm64, so calls go through wrappers that take the GameCube
 * width (src/host/libc.c). Copies and fills the compiler emits itself still call
 * the host functions with a proper size_t. */
#define memcpy skies_memcpy
#define memset skies_memset
#define memmove skies_memmove
#define memcmp skies_memcmp
#define strncpy skies_strncpy
#define strncmp skies_strncmp
#define strncat skies_strncat

/* --- Polling calls the game makes by SDK name ------------------------------------ */

/* The game busy-waits on DVDGetDriveStatus while a load completes (audio_system_start through
 * disc_error_message_for_status). Aurora defines it under the same name, so the call would skip the
 * port's interrupt delivery and the completion would never run; the bridge's version
 * delivers pending interrupts first (src/sdk/dvd.c). */
#define DVDGetDriveStatus skies_dvd_get_drive_status

/* --- Time ----------------------------------------------------------------------- */

/* The game reads the time base through OSGetTime and OSGetTick (the battle RNG seed,
 * battle_mode_state_machine; MusyX's DMA timestamps; the play-time alarm). Aurora defines both under
 * the same names on its own clock; the port's versions (src/host/os.c) return the
 * virtual clock instead under --fast, so a scripted run is reproducible. */
#define OSGetTime skies_os_get_time
#define OSGetTick skies_os_get_tick

/* --- Music sequence calls ---------------------------------------------------------- */

/* The game starts, stops, fades, pauses and polls its music only through these MusyX
 * calls (docs/audio.md, "How the game plays music"). Outside MusyX's own units
 * (SKIES_MUSYX_UNIT, from tools/port/xform.py), they go through the Dreamcast music
 * (src/features/music/dc_music.c, decision 0018), which passes every sequence it does not
 * play itself on to MusyX. */
#ifndef SKIES_MUSYX_UNIT
#define fn_8027BF0C skies_music_seq_play           /* sndSeqPlayEx */
#define fn_8026DB6C skies_music_seq_get_valid      /* sndSeqGetValid */
#define fn_8026DB9C skies_music_seq_pause          /* sndSeqPause */
#define fn_8026DBD4 skies_music_seq_stop           /* sndSeqStop */
#define fn_8026DC54 skies_music_seq_continue       /* sndSeqContinue */
#define fn_8026DCE4 skies_music_seq_volume         /* sndSeqVolume */
#define fn_8026DD4C skies_music_seq_set_midi_ctrl14 /* sndSeqSetMidiCtrl14 */
#endif

#endif /* SKIES_PRELUDE_H */
