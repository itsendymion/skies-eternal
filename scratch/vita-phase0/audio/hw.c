/*
 * The audio hardware under MusyX for the standalone audio benchmark: what
 * src/host/audio.c, os.c, libc.c and interrupts.c give MusyX in the port, without SDL
 * or aurora. The AI clock is driven by the benchmark (bench_frame) instead of a timer,
 * and OSGetTick is a virtual clock that advances 5 ms per sound frame, so MusyX's
 * cycle budget (salCtrlDsp's delay) never drops voices whatever the CPU's speed.
 */
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int u32;
typedef int BOOL;

#define MEM1_SIZE (64u * 1024 * 1024)
#define ARAM_SIZE (16u * 1024 * 1024)

unsigned char *bench_mem1;
static unsigned char *bench_aram;
static unsigned int bench_mem1_used;
unsigned long long bench_ticks; /* the virtual clock, in 40.5 MHz timer ticks */

/* --- memory ------------------------------------------------------------------- */

void bench_hw_init(void) {
    if (bench_mem1 == NULL) {
        bench_mem1 = aligned_alloc(64, MEM1_SIZE);
        bench_aram = aligned_alloc(64, ARAM_SIZE);
    }
    memset(bench_mem1, 0, MEM1_SIZE);
    memset(bench_aram, 0, ARAM_SIZE);
    bench_mem1_used = 0x10000; /* keep guest address 0x80000000 and nearby unused */
}

/* The game's allocation hooks (audio_system_allocate_hook): zeroed blocks in MEM1. */
void *bench_alloc(u32 size) {
    unsigned int at = (bench_mem1_used + 31) & ~31u;
    if (at + size > MEM1_SIZE) {
        fprintf(stderr, "bench: MEM1 full\n");
        abort();
    }
    bench_mem1_used = at + size;
    memset(bench_mem1 + at, 0, size);
    return bench_mem1 + at;
}

void bench_free(void *block) { (void)block; }

unsigned int skies_guest_address(const void *host) {
    const unsigned char *p = host;
    if (host == NULL) return 0;
    if (p >= bench_mem1 && p < bench_mem1 + MEM1_SIZE) return 0x80000000u + (unsigned int)(p - bench_mem1);
    fprintf(stderr, "bench: guest address of %p, outside MEM1\n", host);
    abort();
}

void *skies_host_address(unsigned int guest) {
    if (guest == 0) return NULL;
    if (guest >= 0x80000000u && guest - 0x80000000u < MEM1_SIZE) return bench_mem1 + (guest - 0x80000000u);
    fprintf(stderr, "bench: host address of 0x%08X, outside MEM1\n", guest);
    abort();
}

/* OSPhysicalToCached (aurora): MEM1's host base for physical 0. */
void *OSPhysicalToCached(u32 physical) { return bench_mem1 + physical; }

void *ARGetStorageAddress(void) { return bench_aram; }
u32 ARGetSize(void) { return ARAM_SIZE; }

void skies_aram_write(u32 aram, const void *source, u32 length) {
    if (aram > ARAM_SIZE || length > ARAM_SIZE - aram) {
        fprintf(stderr, "bench: ARAM write outside ARAM\n");
        return;
    }
    memcpy(bench_aram + aram, source, length);
}

void skies_aram_read(void *destination, u32 aram, u32 length) {
    if (aram > ARAM_SIZE || length > ARAM_SIZE - aram) return;
    memcpy(destination, bench_aram + aram, length);
}

void *skies_memcpy(void *d, const void *s, size_t n) { return memcpy(d, s, n); }
void *skies_memset(void *d, int c, size_t n) { return memset(d, c, n); }

/* OSBaseAddress: the bus clock is read at +0xF8 (SKIES_BUS_CLOCK). */
static u32 os_globals[0x100 / 4] = {[0xF8 / 4] = 162000000u};
uintptr_t OSBaseAddress = (uintptr_t)os_globals;

unsigned int skies_os_get_tick(void) { return (unsigned int)bench_ticks; }

/* --- interrupts --------------------------------------------------------------- */

typedef void (*SkiesInterruptHandler)(void *context);
static struct { SkiesInterruptHandler handler; void *context; } queue[64];
static int queue_head, queue_tail;
static int interrupts_enabled = 1;
static int delivering;

void skies_interrupt_post(SkiesInterruptHandler handler, void *context) {
    int next = (queue_tail + 1) % 64;
    if (next == queue_head) {
        fprintf(stderr, "bench: interrupt queue full\n");
        abort();
    }
    queue[queue_tail].handler = handler;
    queue[queue_tail].context = context;
    queue_tail = next;
}

void skies_interrupt_poll(void) {
    if (!interrupts_enabled || delivering) return;
    delivering = 1;
    while (queue_head != queue_tail) {
        SkiesInterruptHandler h = queue[queue_head].handler;
        void *c = queue[queue_head].context;
        queue_head = (queue_head + 1) % 64;
        interrupts_enabled = 0;
        h(c);
        interrupts_enabled = 1;
    }
    delivering = 0;
}

BOOL OSDisableInterrupts(void) {
    BOOL was = interrupts_enabled;
    interrupts_enabled = 0;
    return was;
}

BOOL OSEnableInterrupts(void) {
    BOOL was = interrupts_enabled;
    interrupts_enabled = 1;
    skies_interrupt_poll();
    return was;
}

BOOL OSRestoreInterrupts(BOOL level) {
    BOOL was = interrupts_enabled;
    interrupts_enabled = level;
    if (level) skies_interrupt_poll();
    return was;
}

void DCFlushRange(void *a, u32 n) { (void)a; (void)n; }
void DCFlushRangeNoSync(void *a, u32 n) { (void)a; (void)n; }
void DCInvalidateRange(void *a, u32 n) { (void)a; (void)n; }
void fn_80232E94(void *a, u32 n) { (void)a; (void)n; } /* DCStoreRange */
void fn_80232EF0(void *a, u32 n) { (void)a; (void)n; } /* DCStoreRangeNoSync */
void fn_80231A18(void) {}                              /* PPCSync */

/* --- AI ----------------------------------------------------------------------- */

typedef void (*AIDMACallback)(void);
static AIDMACallback ai_callback;
static int ai_running;

void fn_80241AB4(unsigned char *stack) { (void)stack; }               /* AIInit */
void *fn_802416A0(void *callback) {                                    /* AIRegisterDMACallback */
    AIDMACallback previous = ai_callback;
    ai_callback = (AIDMACallback)callback;
    return (void *)previous;
}
void fn_802416E4(u32 address, u32 length) { (void)address; (void)length; } /* AIInitDMA */
void fn_8024176C(void) { ai_running = 1; }                             /* AIStartDMA */
void fn_80241784(void) { ai_running = 0; }                             /* AIStopDMA */

/* One AI buffer ends: what deliver_ai does for one due interrupt. */
void bench_ai_interrupt(void) {
    bench_ticks += 202500; /* 5 ms at 40.5 MHz */
    if (ai_running && ai_callback) ai_callback();
    skies_interrupt_poll();
}

/* --- DSP ---------------------------------------------------------------------- */

typedef struct MusyXTask {
    u32 field_00, field_04, field_08;
    void *field_0C;
    u32 field_10, field_14;
    void *field_18;
    u32 field_1C, field_20;
    unsigned short field_24, field_26;
    void (*init_callback)(void);
    void (*resume_callback)(void);
    u32 field_30, field_34;
} MusyXTask;

static MusyXTask *dsp_task;
static int dsp_awaiting_token;
void skies_dsp_run(const void *command_list);
extern unsigned long long bench_now_us(void);
unsigned long long bench_dsp_us; /* time spent in the host DSP */

static void deliver_dsp_init(void *context) {
    MusyXTask *task = context;
    if (task->init_callback) task->init_callback();
}
static void deliver_dsp_resume(void *context) {
    MusyXTask *task = context;
    if (task->resume_callback) task->resume_callback();
}

void fn_80243E44(void) {}                                   /* DSPInit */
void *fn_80243FA0(void *task) {                             /* DSPAddTask */
    dsp_task = task;
    dsp_awaiting_token = 0;
    skies_interrupt_post(deliver_dsp_init, task);
    skies_interrupt_poll();
    return task;
}
void fn_80243E30(u32 mail) {                                /* DSPSendMailToDSP */
    if ((mail >> 16) == 0xBABE) {
        dsp_awaiting_token = 1;
        return;
    }
    if (dsp_awaiting_token && dsp_task) {
        void *list = skies_host_address(mail);
        dsp_awaiting_token = 0;
        if (list) {
            unsigned long long t0 = bench_now_us();
            skies_dsp_run(list);
            bench_dsp_us += bench_now_us() - t0;
        }
        skies_interrupt_post(deliver_dsp_resume, dsp_task);
    }
}
void skies_musyx_delay_trace(u32 delay) { (void)delay; }
u32 fn_80243DF8(void) { return 0; }                         /* DSPCheckMailToDSP */
void fn_80243F50(void) {}
u32 fn_80243F90(void) { return 0; }
void fn_80243F08(void) {}

/* --- AR ----------------------------------------------------------------------- */

u32 fn_802421B8(void) { return 0x4000; } /* ARGetBaseAddress */
u32 fn_802421C0(void) { return ARAM_SIZE; } /* ARGetSize */

/* --- aux effect work areas (src/host/audio.c) ------------------------------------ */

static struct { const void *aux; void *work; unsigned int size; } aux_works[4];

void *skies_musyx_aux_work(const void *aux, unsigned int size) {
    int free_slot = -1;
    for (int i = 0; i < 4; i++) {
        if (aux_works[i].aux == aux) return aux_works[i].work;
        if (free_slot < 0 && aux_works[i].aux == NULL) free_slot = i;
    }
    if (free_slot < 0) abort();
    aux_works[free_slot].aux = aux;
    aux_works[free_slot].work = calloc(1, size);
    aux_works[free_slot].size = size;
    return aux_works[free_slot].work;
}

void skies_musyx_aux_release(const void *aux) {
    for (int i = 0; i < 4; i++)
        if (aux_works[i].aux == aux) {
            free(aux_works[i].work);
            aux_works[i].aux = NULL;
        }
}

/* --- math and libc bridges (src/host/os.c, libc.c, sdk/bridge_generated.c) ------------- */

u32 fn_8025A1A4(float value) {
    double d = value;
    if (d < 0.0) return 0;
    if (!(d < 4294967296.0)) return 0xFFFFFFFFu;
    if (d < 2147483648.0) return (u32)(int)d;
    return (u32)(int)(d - 2147483648.0) + 0x80000000u;
}
double fn_802623AC(double a) { return floor(a); }
double fn_802629D0(double a, double b) { return fmod(a, b); }
double fn_802629F0(double a, double b) { return pow(a, b); }

/* --- logging and traps --------------------------------------------------------- */

void skies_log(int level, const char *module, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    fprintf(stderr, "[%s] ", module);
    vfprintf(stderr, format, ap);
    fprintf(stderr, "\n");
    va_end(ap);
}
void skies_exit(int status) { exit(status); }
unsigned int skies_vi_frames(void) { return (unsigned int)(bench_ticks / 675675); }

void skies_trap(const char *name) {
    fprintf(stderr, "bench: trap: %s\n", name);
    abort();
}
#define TRAP(name) void name(void) { skies_trap(#name); }
TRAP(hwChangeStudio)
TRAP(hwSetSaveSampleCallback)
TRAP(salCrossProduct)
TRAP(salInvertMatrix)
TRAP(synthFXGetMaxVoices)
