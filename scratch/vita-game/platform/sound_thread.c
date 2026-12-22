/*
 * MusyX's 5 ms ticks (its sequencer, voices and mixing, about a fifth of a busy frame) on core 2.
 *
 * audio.c hands over the ticks that are due (vita_sound_ticks) and the game goes on. Every call
 * the game makes into MusyX goes through a trampoline (sound_calls.py) that first waits until
 * those ticks are done, so the game never sees MusyX at any other moment than it would with the
 * ticks on its own thread; MusyX shares no data with the game but through those calls. What
 * MusyX does to interrupts, and posts as interrupts, stays on this thread while a tick runs
 * (interrupts.c). The one function of the game's that a tick calls, a stream's request for
 * more samples, starts disc reads, so it must run at the moment it always did: when a stream can
 * reach the end of its half in the ticks handed over (vita_streams_idle), the game waits for them
 * there and then and answers the request; in all others the answer is "not yet", given here.
 */
#include "vita_game.h"
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>

static void (*tick)(void);
static atomic_uint due, done; /* ticks handed over and finished; `due` is the game's */
static atomic_int waiting, asked;
static SceUID work, back, answered;
static void *worker; /* its thread pointer */
static int answering;
static int idle; /* no stream needs the game in the ticks handed over */
static int clear; /* ticks more, not handed over yet, that the same is known of */
static struct { void (*handler)(void *); void *context; } posted[64];
static unsigned posted_head, posted_tail;
static struct { unsigned (*function)(unsigned, unsigned, unsigned, unsigned, unsigned); unsigned arguments[5], result; } question;
/* What the game tells MusyX and takes no answer to: run by the thread after the ticks handed over before it,
 * so at the moment it always was. Each counts as a tick in `due` and `done`. */
enum { ORDERS = 32 };
static struct { void (*function)(int, int, int, int); int arguments[4]; unsigned unit; } orders[ORDERS];
static atomic_uint spent; /* microseconds in ticks */
static unsigned waited;

static inline void *thread_pointer(void) {
    void *pointer;
    __asm__("mrc p15, 0, %0, c13, c0, 3" : "=r"(pointer));
    return pointer;
}
int vita_on_sound_thread(void) { return worker != NULL && thread_pointer() == worker; }

static void wake_game(void) {
    if (atomic_load(&waiting)) {
        sceKernelSignalSema(back, 1);
    }
}

/* skies_interrupt_post on this thread: run after the handler that posted it, in order. */
void vita_sound_post(void (*handler)(void *), void *context) {
    if (posted_tail - posted_head == 64) {
        fprintf(stderr, "the sound thread's queue is full\n");
        abort();
    }
    posted[posted_tail % 64].handler = handler;
    posted[posted_tail++ % 64].context = context;
}

static SceUID sound_thread;
/* For the watchdog: the thread, the ticks handed over and done, and whether either side waits. */
void vita_sound_state(int state[5]) {
    state[0] = sound_thread, state[1] = (int)atomic_load(&due), state[2] = (int)atomic_load(&done);
    state[3] = atomic_load(&waiting), state[4] = atomic_load(&asked);
}

static int sound_main(SceSize size, void *arguments) {
    (void)size, (void)arguments;
    worker = thread_pointer();
    for (;;) {
        while (atomic_load(&done) == atomic_load(&due)) {
            sceKernelWaitSema(work, 1, NULL);
        }
        const unsigned start = sceKernelGetProcessTimeLow();
        const unsigned unit = atomic_load(&done);
        if (orders[unit % ORDERS].function != NULL && orders[unit % ORDERS].unit == unit) {
            const int *a = orders[unit % ORDERS].arguments;
            orders[unit % ORDERS].function(a[0], a[1], a[2], a[3]);
            orders[unit % ORDERS].function = NULL;
        } else {
            tick();
        }
        while (posted_head != posted_tail) {
            const unsigned at = posted_head++ % 64;
            posted[at].handler(posted[at].context);
        }
        atomic_fetch_add(&spent, sceKernelGetProcessTimeLow() - start);
        atomic_fetch_add(&done, 1);
        if (atomic_load(&done) == atomic_load(&due)) {
            wake_game();
        }
    }
    return 0;
}

int skies_interrupt_set_delivering(int value); /* src/host/interrupts.c */

void vita_sound_join(void) {
    if (atomic_load(&done) == atomic_load_explicit(&due, memory_order_relaxed) || answering || vita_on_sound_thread()) {
        return;
    }
    const unsigned start = sceKernelGetProcessTimeLow();
    while (atomic_load(&done) != atomic_load(&due)) {
        if (atomic_load(&asked)) {
            const int before = skies_interrupt_set_delivering(1); /* as inside the AI's interrupt */
            const unsigned *a = question.arguments;
            answering = 1;
            question.result = question.function(a[0], a[1], a[2], a[3], a[4]);
            answering = 0;
            skies_interrupt_set_delivering(before);
            atomic_store(&asked, 0);
            sceKernelSignalSema(answered, 1);
            continue;
        }
        atomic_store(&waiting, 1);
        if (atomic_load(&done) != atomic_load(&due) && !atomic_load(&asked)) {
            sceKernelWaitSema(back, 1, NULL);
        }
        atomic_store(&waiting, 0);
    }
    waited += sceKernelGetProcessTimeLow() - start;
}

/* The same for the call numbered `call` of sound_calls.py, with the time each one waited. */
static void forget_certain(void);
static unsigned waited_for[64], waits_for[64];
void vita_sound_join_for(int call) {
    if (vita_on_sound_thread()) {
        return; /* a tick's own (fn_80286A04, each time): what is known of the ticks to come counts it already */
    }
    const unsigned before = waited;
    vita_sound_join();
    if (call != 0) { /* 0, fn_8026DB6C, only looks */
        clear = 0; /* the call may start a stream */
        forget_certain(); /* or stop a sequence */
    }
    if (waited != before) {
        waited_for[call] += waited - before;
        waits_for[call]++;
    }
}

/* The game asks every frame, right after handing over that frame's ticks, whether its sequences still
 * play (fn_8026DB6C): waiting for the ticks took 10 ms of a frame. So each one asked about is looked at
 * whenever the thread is at rest, for how many ticks it is certain to play on (src/musyx/fn_80269CA8.c), and
 * the question is answered from that while the ticks handed over stay within them. One that has gone stays gone:
 * no tick starts a sequence under an old number. */
extern int vita_sequence_certain(unsigned key);
extern unsigned waited_fn_8026DB6C(unsigned key); /* sound_calls.s */
static struct { unsigned key, until; int certain; } known[8];
static unsigned known_next;

static void forget_certain(void) {
    for (int i = 0; i < 8; i++) {
        known[i].certain = 0;
    }
}

static void look_at_sequences(void) { /* with no tick running, before any is handed over */
    for (int i = 0; i < 8; i++) {
        const int ticks = known[i].key != 0 ? vita_sequence_certain(known[i].key) : 0;
        known[i].certain = ticks;
        known[i].until = atomic_load_explicit(&due, memory_order_relaxed) + (unsigned)(ticks < 0 ? 0 : ticks);
    }
}

unsigned vita_asked_fn_8026DB6C(unsigned key) {
    int i = 0;
    while (i < 8 && known[i].key != key) {
        i++;
    }
    if (i < 8 && (known[i].certain < 0 || (known[i].certain > 0 && (int)(known[i].until - atomic_load_explicit(&due, memory_order_relaxed)) >= 0))) {
        const unsigned answer = known[i].certain > 0;
        static int check = -1;
        if (check < 0) {
            check = getenv("VITA_SOUND_CHECK") != NULL;
        }
        if (check && waited_fn_8026DB6C(key) != answer) {
            fprintf(stderr, "the sound thread was wrong about sequence %08x: said %u\n", key, answer);
            abort();
        }
        return answer;
    }
    if (i == 8) {
        known[known_next++ % 8].key = key;
    }
    const unsigned plays = waited_fn_8026DB6C(key);
    if (!answering) {
        look_at_sequences(); /* the thread is at rest now */
    }
    return plays;
}

static int order(void (*function)(int, int, int, int), int a, int b, int c, int d) {
    const unsigned unit = atomic_load_explicit(&due, memory_order_relaxed);
    if (worker == NULL || answering || vita_on_sound_thread() || atomic_load(&done) == unit) {
        return 0;
    }
    if (unit - atomic_load(&done) >= ORDERS) {
        return 0;
    }
    orders[unit % ORDERS].arguments[0] = a, orders[unit % ORDERS].arguments[1] = b;
    orders[unit % ORDERS].arguments[2] = c, orders[unit % ORDERS].arguments[3] = d;
    orders[unit % ORDERS].unit = unit;
    orders[unit % ORDERS].function = function;
    atomic_fetch_add(&due, 1);
    sceKernelSignalSema(work, 1);
    return 1;
}
#undef fn_8026DCE4
#undef fn_8026DD4C
/* A sequence's volume. With mode 0 it goes on whatever the volume, and no stream starts, so what is known stays so. */
extern void fn_8026DCE4(int volume, int time, unsigned key, int mode), waited_fn_8026DCE4(int volume, int time, unsigned key, int mode);
void vita_asked_fn_8026DCE4(int volume, int time, unsigned key, int mode) {
    if ((mode & 0xFF) != 0 || !order((void (*)(int, int, int, int))fn_8026DCE4, volume, time, (int)key, mode)) {
        waited_fn_8026DCE4(volume, time, key, mode);
    }
}
/* A MIDI controller of a sequence (fish_point.c). It says whether the sequence is there, which no caller reads. */
extern int fn_8026DD4C(unsigned key, int channel, int controller, int value), waited_fn_8026DD4C(unsigned key, int channel, int controller, int value);
int vita_asked_fn_8026DD4C(unsigned key, int channel, int controller, int value) {
    if (order((void (*)(int, int, int, int))fn_8026DD4C, (int)key, channel, controller, value)) {
        return 1;
    }
    return waited_fn_8026DD4C(key, channel, controller, value);
}

extern const char vita_sound_call_names[][9]; /* sound_calls.s */
void vita_sound_print_waits(unsigned frames) {
    for (int i = 0; i < 64; i++) {
        if (waited_for[i] / frames >= 100) {
            fprintf(stderr, "  waited %.2f ms a frame in %.1f calls of fn_%s\n", waited_for[i] / 1e3 / frames, (double)waits_for[i] / frames,
                    vita_sound_call_names[i]);
        }
        waited_for[i] = waits_for[i] = 0;
    }
}

/* The stream callback, as MusyX has it: asks the game's thread, unless it is the game's. */
extern unsigned audio_stream_transfer_callback(unsigned, unsigned, unsigned, unsigned, unsigned);
unsigned vita_asked_audio_stream_transfer_callback(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e) {
    if (!vita_on_sound_thread()) {
        return audio_stream_transfer_callback(a, b, c, d, e);
    }
    if (idle) {
        return 0;
    }
    question.function = audio_stream_transfer_callback;
    question.arguments[0] = a, question.arguments[1] = b, question.arguments[2] = c, question.arguments[3] = d, question.arguments[4] = e;
    atomic_store(&asked, 1);
    wake_game();
    sceKernelWaitSema(answered, 1, NULL);
    return question.result;
}

extern int vita_streams_idle(int ticks), vita_streams_still_idle(void); /* src/musyx/fn_8026E41C.c */

/* Game thread: `count` ticks are due. A frame's two deliveries come one right after the other,
 * so the second must not wait for the first: with the thread at rest, the streams are asked about
 * more ticks than are due, and deliveries within those are handed over without waiting, unless
 * the game called MusyX or touched a stream since. That also bounds how far the sound is behind. */
void vita_sound_ticks(void (*callback)(void), int count) {
    static int apart = -1;
    if (apart < 0) {
        const char *setting = getenv("VITA_SOUND_THREAD"); /* 0: on the game's thread */
        apart = setting == NULL || setting[0] != '0';
        if (apart) {
            work = sceKernelCreateSema("sound work", 0, 0, 0x7FFFFFFF, NULL);
            back = sceKernelCreateSema("sound back", 0, 0, 0x7FFFFFFF, NULL);
            answered = sceKernelCreateSema("sound answer", 0, 0, 0x7FFFFFFF, NULL);
            sound_thread = sceKernelCreateThread("sound", sound_main, 0x10000100 - 10, 256 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL);
            sceKernelStartThread(sound_thread, 0, NULL);
        }
    }
    if (!apart) {
        for (; count > 0; count--) {
            callback();
            skies_interrupt_run_posted();
        }
        return;
    }
    if (clear >= count && callback == tick && !answering && vita_streams_still_idle()) {
        clear -= count;
        atomic_fetch_add(&due, (unsigned)count);
        sceKernelSignalSema(work, 1);
        return;
    }
    vita_sound_join();
    look_at_sequences();
    tick = callback;
    clear = 0;
    idle = 0;
    for (int times = 8; times != 0 && !idle; times /= 2) {
        if (vita_streams_idle(count * times)) {
            idle = 1;
            clear = count * (times - 1);
        }
    }
    atomic_fetch_add(&due, (unsigned)count);
    sceKernelSignalSema(work, 1);
    if (!idle) {
        vita_sound_join();
    }
}

void vita_sound_times(unsigned *ticks, unsigned *waits) {
    *ticks = atomic_exchange(&spent, 0);
    *waits = waited;
    waited = 0;
}
