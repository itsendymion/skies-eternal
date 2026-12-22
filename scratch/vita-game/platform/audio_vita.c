/*
 * The sound the game mixes (160 stereo samples at 32 kHz for each 5 ms of its clock, dsp.c), to the
 * Vita's speakers: audio_output.c's part, with the system's audio port in place of SDL's device.
 *
 * Samples wait in a ring between the sound thread (or the game's) and a thread here that hands the
 * port 256 at a time. It starts at START_MS waiting, refills after running dry, and leans on the
 * speed by one sample in 256 to keep about TARGET_MS; the Vita's clock and the game's are the same,
 * so that mends only what a slow or fast stretch left. As on the Mac nothing plays under --fast
 * without --pace, or with --mute.
 *
 * VITA_SOUND_KEEP=N keeps the first N seconds handed to the port (silence between included) and writes
 * them as played.raw when they are full; errors.txt says how often the sound ran dry.
 */
#include "vita_game.h"
#include "../../../src/host/platform.h"
#include <psp2/audioout.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { RATE = 32000, RING = 1 << 14, BLOCK = 256, START_MS = 60, TARGET_MS = 80 };
#define MS(n) ((n) * (RATE / 1000))

typedef struct { short left, right; } Sample;
static Sample ring[RING];
static atomic_uint written, taken; /* samples ever; written is the mixer's, taken the port thread's */
static atomic_uint dry, dropped;
static int muted, tried, port = -1;
static Sample *kept;
static unsigned keep, kept_count;

void skies_audio_mute(void) { muted = 1; }

static void keep_block(const Sample *block) {
    if (kept == NULL) {
        return;
    }
    memcpy(kept + kept_count, block, BLOCK * sizeof(Sample));
    kept_count += BLOCK;
    if (kept_count + BLOCK > keep) {
        FILE *f = fopen("ux0:/data/skies-game/played.raw", "wb");
        if (f != NULL) {
            fwrite(kept, sizeof(Sample), kept_count, f);
            fclose(f);
        }
        free(kept);
        kept = NULL;
        fprintf(stderr, "kept %u samples as played\n", kept_count);
    }
}

static int play(SceSize size, void *arguments) {
    static Sample blocks[2][BLOCK]; /* the port reads one while the next is filled */
    int filling = 0, playing = 0, leaned = 0;
    (void)size, (void)arguments;
    for (;;) {
        Sample *out = blocks[filling];
        const unsigned at = atomic_load(&taken), waiting = atomic_load(&written) - at;
        if (!playing && waiting >= MS(START_MS)) {
            playing = 1;
        } else if (playing && waiting < BLOCK + 2) {
            playing = 0;
            atomic_fetch_add(&dry, 1);
        }
        if (!playing) {
            memset(out, 0, sizeof(blocks[0]));
        } else {
            /* every other block at most, so the pitch moves by 0.2%, as on the Mac */
            const int lean = leaned ? 0 : waiting > MS(TARGET_MS + 25) ? 1 : waiting < MS(TARGET_MS - 50) ? -1 : 0;
            leaned = lean != 0;
            if (lean == 0) {
                for (int i = 0; i < BLOCK; i++) {
                    out[i] = ring[(at + i) % RING];
                }
            } else {
                for (int i = 0; i < BLOCK; i++) {
                    const int where = i * (BLOCK + lean), part = where % BLOCK;
                    const Sample a = ring[(at + where / BLOCK) % RING], b = ring[(at + where / BLOCK + 1) % RING];
                    out[i].left = (short)(a.left + (b.left - a.left) * part / BLOCK);
                    out[i].right = (short)(a.right + (b.right - a.right) * part / BLOCK);
                }
            }
            atomic_store(&taken, at + BLOCK + lean);
        }
        keep_block(out);
        sceAudioOutOutput(port, out); /* returns when the block before has been played */
        filling ^= 1;
    }
    return 0;
}

static void open_port(void) {
    if (!muted && skies_fast() && !skies_paced()) {
        return; /* asked again each time until the pacing starts */
    }
    tried = 1;
    if (muted) {
        return;
    }
    /* the main port takes 48 kHz only */
    port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, BLOCK, RATE, SCE_AUDIO_OUT_MODE_STEREO);
    if (port < 0) {
        fprintf(stderr, "[ERROR] no sound: %08x\n", (unsigned)port);
        return;
    }
    const char *setting = getenv("VITA_SOUND_KEEP");
    if (setting != NULL) {
        keep = (unsigned)atoi(setting) * RATE;
        kept = malloc(keep * sizeof(Sample));
    }
    const SceUID thread = sceKernelCreateThread("speakers", play, 0x10000100 - 20, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL);
    sceKernelStartThread(thread, 0, NULL);
}

void skies_audio_output(const short *samples, unsigned int frames) {
    if (!tried) {
        open_port();
    }
    if (port < 0) {
        return;
    }
    const unsigned at = atomic_load(&written);
    if (at - atomic_load(&taken) > MS(250)) {
        atomic_fetch_add(&dropped, 1);
        return;
    }
    for (unsigned i = 0; i < frames; i++) {
        ring[(at + i) % RING] = (Sample){samples[i * 2], samples[i * 2 + 1]};
    }
    atomic_store(&written, at + frames);
}

unsigned int skies_audio_output_device(void) { return port >= 0; }

/* Since the last call: times the sound ran dry, blocks dropped; and the milliseconds waiting now. 0 when nothing plays. */
int vita_speakers(unsigned *ran_dry, unsigned *drops, unsigned *ms) {
    *ran_dry = atomic_exchange(&dry, 0), *drops = atomic_exchange(&dropped, 0);
    *ms = (atomic_load(&written) - atomic_load(&taken)) / MS(1);
    return port >= 0;
}
