/* Phase 2: plays recorded frames through gxr on the Vita and times them. Reads every .gxr in
 * ux0:data/skies-vita/frames, shows each for a few seconds, and writes
 * ux0:data/skies-vita/results.txt and a picture of each (shots/<name>.ppm). Needs no
 * buttons: it ends by itself. START ends it early. */
#include "../gl.h"
#include "../recording.h"

#include <psp2/ctrl.h>
#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int _newlib_heap_size_user = 96 * 1024 * 1024;
unsigned int sceUserMainThreadStackSize = 1024 * 1024;

#define FOLDER "ux0:data/skies-vita/"
static FILE *out;
static u64 now(void) { return sceKernelGetProcessTimeWide(); }

static int stopped(void) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(0, &pad, 1);
    return (pad.buttons & SCE_CTRL_START) != 0;
}

static void say(const char *format, ...) __attribute__((format(printf, 1, 2)));
static void say(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(out, format, args);
    va_end(args);
    fflush(out);
}

static void errors(const char *where) {
    GLenum e;
    int n = 0;
    while ((e = glGetError()) != 0 && n++ < 4) {
        say("  GL error 0x%x after %s\n", e, where);
    }
}

static void picture(const char *name, int width, int height) {
    char path[160];
    u8 *pixels = malloc((size_t)width * height * 4);
    FILE *f;
    int i;
    snprintf(path, sizeof(path), FOLDER "shots/%s.ppm", name);
    f = fopen(path, "wb");
    if (pixels != NULL && f != NULL) {
        gxr_read(pixels);
        errors("reading the picture");
        for (i = 0; i < width * height; i++) {
            memmove(pixels + i * 3, pixels + i * 4, 3);
        }
        fprintf(f, "P6\n%d %d\n255\n", width, height);
        fwrite(pixels, 1, (size_t)width * height * 3, f);
    }
    if (f != NULL) {
        fclose(f);
    }
    free(pixels);
}

static void play(const char *name, int width, int height, int shown) {
    enum { WARM = 10, FRAMES = 120 };
    char path[160];
    u64 start, cpu = 0, gl = 0, began = 0;
    int i, programs = gxr_program_count();
    snprintf(path, sizeof(path), FOLDER "frames/%s", name);
    if (!recording_open(path)) {
        say("%s: cannot be read\n", name);
        return;
    }
    start = now();
    recording_next_frame();
    recording_next_frame();
    errors("the first play");
    say("%s: first play %.0f ms with %d new programs; %u draws in %u batches, %u vertices, %u unsupported\n", name,
        (double)(now() - start) / 1000.0, gxr_program_count() - programs, gxr_counts.draws, gxr_counts.batches,
        gxr_counts.vertices, gxr_counts.unsupported);
    for (i = 0; i < WARM + FRAMES && !stopped(); i++) {
        if (i == WARM) {
            glFinish();
            began = now();
        }
        start = now();
        recording_replay();
        if (i >= WARM) {
            cpu += now() - start;
            gl += gxr_counts.gl_time;
        }
        gxr_show((960 - shown) / 2, 0, shown, 544);
        vglSwapBuffers(GL_FALSE);
    }
    glFinish();
    if (i > WARM) {
        const double n = (i - WARM) * 1000.0, whole = (double)(now() - began) / n;
        say("  %dx%d: %.1f ms a frame in all (%.1f fps); processor %.1f ms, of which GL %.1f and gxr's own %.1f\n", width, height,
            whole, 1000.0 / whole, (double)cpu / n, (double)gl / n, (double)(cpu - gl) / n);
    }
    errors("the timed plays");
    recording_replay();
    picture(name, width, height);
    start = now();
    do { /* hold it: a person can look, and emu.sh captures the window */
        recording_replay();
        gxr_show((960 - shown) / 2, 0, shown, 544);
        vglSwapBuffers(GL_FALSE);
    } while (now() - start < 1200000 && !stopped());
    recording_close();
    gxr_forget();
}

int main(void) {
    const int width = 720, height = 544;
    SceUID folder;
    SceIoDirent entry;
    char names[32][64];
    int count = 0, i;
    sceIoMkdir(FOLDER, 0777);
    sceIoMkdir(FOLDER "shots", 0777);
    out = fopen(FOLDER "results.txt", "w");
    freopen(FOLDER "log.txt", "w", stderr);
    setvbuf(stderr, NULL, _IONBF, 0);
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    vglInitExtended(0, 960, 544, 24 * 1024 * 1024, SCE_GXM_MULTISAMPLE_NONE);
    vglWaitVblankStart(GL_FALSE);
    say("vitaGL started: %s; processor %d MHz, graphics %d MHz\n", glGetString(GL_VERSION), scePowerGetArmClockFrequency(),
        scePowerGetGpuClockFrequency());
    gxr_clock = now;
    gxr_init(width, height);
    errors("gxr_init");
    folder = sceIoDopen(FOLDER "frames");
    memset(&entry, 0, sizeof(entry));
    while (folder >= 0 && count < 32 && sceIoDread(folder, &entry) > 0) {
        const size_t length = strlen(entry.d_name);
        if (length > 4 && length < 64 && strcmp(entry.d_name + length - 4, ".gxr") == 0) {
            strcpy(names[count++], entry.d_name);
        }
    }
    if (folder >= 0) {
        sceIoDclose(folder);
    }
    say("%d recordings\n", count);
    for (i = 0; i < count && !stopped(); i++) {
        play(names[i], width, height, width);
    }
    say("done: %d programs\n", gxr_program_count());
    fclose(out);
    sceKernelExitProcess(0);
    return 0;
}
