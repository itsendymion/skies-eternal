/* The reader's side of drawing: gxr (scratch/vita-gles) on the stream of the running game. */
#include "../../vita-gles/state.h"
#include "vita_game.h"
#include "../../vita-gles/gl.h"
#include <psp2/display.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/message_dialog.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { HEIGHT = 544 };
static int picture_width = 720; /* 960 with --widescreen */

u32 gxr_memory_changed;
const u8 *gxr_memory(u64 address, u32 size, u32 *version) {
    (void)size;
    *version = 0;
    return (const u8 *)(uintptr_t)address;
}

/*
 * env VITA_HASH=1: a hash of every array element the frame's vertices index, read where a
 * renderer would read it and when. Runs with and without the overlap (SKIES_DECODE_OVERLAP=0)
 * must give the same line for every frame (hash.txt).
 */
static int hashing = -1;
static u32 frame_hash = 2166136261u, frame_elements;

static void hash_vertices(u32 format, u32 count, const u8 *vertices, u32 vertex_size) {
    static const u8 bytes[8] = {1, 1, 2, 2, 4, 4, 4, 4}, colour[8] = {2, 3, 4, 2, 3, 4, 4, 4};
    const u32 lo = gx.cp[0x50], hi = gx.cp[0x60];
    const u32 a = gx.cp[0x70 + format], b = gx.cp[0x80 + format], c = gx.cp[0x90 + format];
    const u32 part[8] = {a >> 21, b, b >> 9, b >> 18, (b >> 27 & 15), c >> 5, c >> 14, c >> 23};
    u32 at = 0, i;
    for (i = 0; i < 9; i++) {
        at += (lo >> i) & 1;
    }
    for (i = 0; i < 12; i++) { /* position, normal, two colours, eight texture coordinates */
        const u32 kind = i < 4 ? (lo >> (9 + 2 * i)) & 3 : (hi >> (2 * (i - 4))) & 3;
        const u32 nine = i == 1 && (a >> 9 & 1);
        const u32 size = i == 0   ? ((a & 1) + 2) * bytes[(a >> 1) & 7]
                         : i == 1 ? (nine ? 9 : 3) * bytes[(a >> 10) & 7]
                         : i < 4  ? colour[(a >> (i == 2 ? 14 : 18)) & 7]
                                  : ((part[i - 4] & 1) + 1) * bytes[(part[i - 4] >> 1) & 7];
        if (kind >= 2) {
            const u32 stride = gx.cp[0xB0 + i] & 0xFF;
            const u8 *base = (const u8 *)(uintptr_t)gx.arrays[i].address;
            if (base != NULL && i >= 4) {
                base = vita_captured(base);
            }
            for (u32 v = 0; v < count && base != NULL; v++) {
                const u8 *p = vertices + v * vertex_size + at;
                const u8 *e = base + (kind == 3 ? (u32)p[0] << 8 | p[1] : p[0]) * stride;
                for (u32 k = 0; k < size; k++) {
                    frame_hash = (frame_hash ^ e[k]) * 16777619u;
                }
            }
            frame_elements += count;
            at += (kind - 1) * (nine && (a >> 31) ? 3 : 1);
        } else if (kind == 1) {
            at += size;
        }
    }
}

/* The textures and palettes the TEV's stages sample at each draw, and the samplers' registers. */
static struct Seen { u64 address; size_t size; u32 hash, frame; } seen[1024]; /* each is read once a frame */
static u32 hash_frames = 1;

static void fold(u32 value) { frame_hash = (frame_hash ^ value) * 16777619u; }
static void hash_memory(u64 address, size_t size) {
    const u32 *p = (const u32 *)(uintptr_t)address;
    struct Seen *s = &seen[((u32)address >> 5) * 0x9E3779B1u >> 22];
    if (p == NULL) {
        return;
    }
    if (s->frame != hash_frames || s->address != address || s->size != size) {
        u32 hash = 2166136261u;
        for (size_t i = 0; i < size / 4; i++) {
            hash = (hash ^ p[i]) * 16777619u;
        }
        *s = (struct Seen){address, size, hash, hash_frames};
    }
    fold(s->hash);
}
static void hash_textures(void) {
    const u32 stages = BITS(gx.bp[0], 10, 4) + 1;
    u32 maps = 0;
    for (u32 i = 0; i < stages; i++) {
        const u32 half = gx.bp[0x28 + i / 2] >> (i & 1 ? 12 : 0);
        if (half >> 6 & 1) {
            maps |= 1u << (half & 7);
        }
    }
    for (u32 map = 0; map < 8; map++) {
        const gx_texture *t = &gx.textures[map];
        if ((maps >> map & 1) && t->address != 0) {
            const u32 at = map < 4 ? map : map + 0x1C;
            fold(gx.bp[0x80 + at]), fold(gx.bp[0x84 + at]), fold(gx.bp[0x88 + at]);
            fold(t->format), fold(t->width), fold(t->height), fold(t->mips);
            hash_memory(t->address, vita_texture_size(t->format, t->width, t->height, t->mips ? 2 : 1));
            if (t->format >= 8 && t->format <= 10 && t->tlut < 20) {
                hash_memory(gx.tluts[t->tlut].address, gx.tluts[t->tlut].entries * 2);
            }
        }
    }
}

/* Game thread, the reader idle at a frame's end. */
void vita_hash_frame(unsigned frame) {
    static FILE *file;
    if (hashing < 0) {
        hashing = getenv("VITA_HASH") != NULL;
    }
    if (!hashing) {
        return;
    }
    if (file == NULL) {
        file = fopen("ux0:/data/skies-game/hash.txt", "w");
    }
    fprintf(file, "%u %08x %u\n", frame, (unsigned)frame_hash, (unsigned)frame_elements);
    frame_hash = 2166136261u, frame_elements = 0, hash_frames++;
}

/* draw.c's functions that reach the GPU, under names of their own (runtime.py): with
 * env VITA_DRAW=0 the stream is only read, and vertices are only measured. */
size_t draw_primitive_gl(u32 command, u32 count, const u8 *vertices, size_t available, const u16 *indices, u32 index_count);
void draw_init_gl(int width, int height);
void draw_copy_gl(int clear);
void draw_clear_frame_gl(void);
static int drawing;

size_t draw_primitive(u32 command, u32 count, const u8 *vertices, size_t available, const u16 *indices, u32 index_count) {
    const size_t size = (size_t)count * draw_vertex_size(command & 7);
    if (hashing > 0) {
        hash_textures();
        if (size <= available) {
            hash_vertices(command & 7, count, vertices, draw_vertex_size(command & 7));
        }
    }
    if (drawing) {
        return draw_primitive_gl(command, count, vertices, available, indices, index_count);
    }
    gx_dirty = 0;
    gxr_counts.draws++;
    gxr_counts.vertices += count;
    return size <= available ? size : 0;
}
size_t draw_strips_gl(const u8 *command, size_t available);
size_t draw_strips(const u8 *command, size_t available) {
    u32 size;
    if (available < 8) {
        return 0;
    }
    if (hashing > 0) {
        hash_textures(); /* the vertices are in the command: no array to read */
    }
    if (drawing) {
        return draw_strips_gl(command, available);
    }
    memcpy(&size, command + 3, 4);
    gx_dirty = 0;
    gxr_counts.draws++;
    return size <= available ? size : 0;
}
void draw_init(int width, int height) {
    if (drawing) {
        draw_init_gl(width, height);
    }
}
void draw_copy(int clear) {
    if (drawing) {
        draw_copy_gl(clear);
    }
}
void draw_clear_frame(void) {
    if (drawing) {
        draw_clear_frame_gl();
    }
}

/* env VITA_SHOTS=900,3000: the pictures of these frames, 720x544 (960x544 with --widescreen), as shot_N.ppm. With VITA_HOLD=1 the picture
 * stays on the screen for three seconds instead: the emulator's can only be taken from its window (emu_shots.py). */
static int take_shot(u32 number) {
    static const char *list = "";
    static int looked;
    char wanted[16], path[64];
    if (!looked) {
        looked = 1;
        list = getenv("VITA_SHOTS") != NULL ? getenv("VITA_SHOTS") : "";
    }
    if (*list == 0) {
        return 0;
    }
    snprintf(wanted, sizeof(wanted), "%u", (unsigned)number);
    for (const char *at = strstr(list, wanted); at != NULL; at = strstr(at + 1, wanted)) {
        const char after = at[strlen(wanted)];
        if ((at == list || at[-1] == ',') && (after == ',' || after == 0)) {
            if (getenv("VITA_HOLD") != NULL) {
                return 1;
            }
            u8 *pixels = malloc((size_t)(picture_width * HEIGHT * 4));
            snprintf(path, sizeof(path), "ux0:/data/skies-game/shot_%u.ppm", (unsigned)number);
            FILE *f = fopen(path, "wb");
            if (f != NULL && pixels != NULL) {
                gxr_read(pixels);
                for (u32 i = 0; i < (u32)(picture_width * HEIGHT); i++) {
                    memmove(pixels + i * 3, pixels + i * 4, 3);
                }
                fprintf(f, "P6\n%d %d\n255\n", picture_width, HEIGHT);
                fwrite(pixels, 1, (size_t)(picture_width * HEIGHT * 3), f);
            }
            if (f != NULL) {
                fclose(f);
            }
            free(pixels);
            return 0;
        }
    }
    return 0;
}

static u64 clock_now(void) { return sceKernelGetProcessTimeWide(); }
static u64 gl_total, end_total, settle_total, vertex_total;
static _Atomic unsigned show_time;
unsigned vita_show_time(void) { return atomic_exchange(&show_time, 0); }

/* Reader: the frame is complete. Shows it and starts the next one's picture. */
static u32 cull_log_frame;
void vita_profile_reader(void); /* profile.c */
extern _Atomic unsigned vita_picture_number; /* screen_watch.c */
static void frame_complete(u32 number, int shown) {
    vita_picture_number = number;
    vita_profile_reader();
    gxr_log_culls = cull_log_frame != 0 && number + 1 == cull_log_frame;
    if (!drawing) {
        return;
    }
    {
        const u64 start = clock_now();
        gxr_frame_end();
        end_total += clock_now() - start;
        gl_total += gxr_counts.gl_time;
        settle_total += gxr_counts.settle_time;
        vertex_total += gxr_counts.vertex_time;
    }
    const int hold = take_shot(number);
    if (shown || hold) {
        const u64 start = sceKernelGetProcessTimeWide();
        gxr_show((960 - picture_width) / 2, 0, picture_width, HEIGHT);
        vglSwapBuffers(GL_FALSE);
        atomic_fetch_add(&show_time, (unsigned)(sceKernelGetProcessTimeWide() - start));
        if (hold) {
            char path[64]; /* a closed file is seen outside the emulator at once */
            snprintf(path, sizeof(path), "ux0:/data/skies-game/hold_%u.txt", (unsigned)number);
            FILE *f = fopen(path, "w");
            if (f != NULL) {
                fclose(f);
            }
            sceKernelDelayThread(3000000);
        }
    }
    if (number % 300 == 0) {
        fprintf(stderr, "  drawn: %u draws in %u batches, %u vertices, %u textures loaded, %d programs (%u compiled, %u from the card), %u things skipped, %u draws off screen, %u batches layered, %u found solid, %u sent quickly\n",
                (unsigned)gxr_counts.draws, (unsigned)gxr_counts.batches, (unsigned)gxr_counts.vertices,
                (unsigned)gxr_counts.decoded, gxr_program_count(), (unsigned)gxr_shaders_compiled, (unsigned)gxr_shaders_loaded, (unsigned)gxr_counts.unsupported, (unsigned)gxr_counts.off_screen, (unsigned)gxr_counts.layered, (unsigned)gxr_counts.found_solid, (unsigned)gxr_counts.quick);
    }
    if (number % 300 == 0) {
        fprintf(stderr, "  a frame: GL calls %.2f ms, state %.2f, vertices %.2f, its end %.2f\n", gl_total / 3e5,
                settle_total / 3e5, vertex_total / 3e5, end_total / 3e5);
        gl_total = end_total = settle_total = vertex_total = 0;
    }
    gxr_frame_begin();
    gxr_trim();
}

/* Threads made without a size (std::thread's, the reader among them) get a stack the shader
 * compiler fits in: the default one overflows there (link.py wraps pthread_create). */
int __real_pthread_create(pthread_t *thread, const pthread_attr_t *given, void *(*start)(void *), void *argument);
int __wrap_pthread_create(pthread_t *thread, const pthread_attr_t *given, void *(*start)(void *), void *argument) {
    pthread_attr_t attributes;
    int result;
    if (given != NULL) {
        return __real_pthread_create(thread, given, start, argument);
    }
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, 1024 * 1024);
    result = __real_pthread_create(thread, &attributes, start, argument);
    pthread_attr_destroy(&attributes);
    return result;
}

static const u8 *moved(const u8 *data) { return vita_captured(data); }

/* Once, by whoever draws first: the game, or a message before it starts. */
static int gl_started;
/* vitaGL shows a picture and its version while it starts. In its place: nothing, on black. */
static GLboolean no_splash(const vglSplashDetails *details) {
    (void)details;
    return GL_TRUE;
}
static void start_gl(void) {
    if (!gl_started) {
        gl_started = 1;
        vglSetCustomSplashscreenHashColor(0, 0, 0, 0);
        vglSetupCustomSplashscreen(no_splash, no_splash, no_splash, GL_TRUE);
        vglInitExtended(0, 960, 544, 24 * 1024 * 1024, SCE_GXM_MULTISAMPLE_NONE);
        vglWaitVblankStart(GL_FALSE);
    }
}

/* Whether the system's shader compiler is where vitaGL looks for it. */
int vita_has_compiler(void) {
    return access("ur0:/data/libshacccg.suprx", F_OK) == 0 || access("ur0:/data/external/libshacccg.suprx", F_OK) == 0;
}

/* The system's own message with an OK button, until it is pressed. Only before the game draws: from then on the reader's
 * thread has vitaGL, and the message is in errors.txt alone. */
void vita_show_message(const char *message) {
    SceMsgDialogParam dialog;
    SceMsgDialogUserMessageParam text;
    if (gl_started) {
        return;
    }
    start_gl();
    sceMsgDialogParamInit(&dialog);
    memset(&text, 0, sizeof(text));
    text.msg = (const SceChar8 *)message;
    text.buttonType = SCE_MSG_DIALOG_BUTTON_TYPE_OK;
    dialog.mode = SCE_MSG_DIALOG_MODE_USER_MSG;
    dialog.userMsgParam = &text;
    if (sceMsgDialogInit(&dialog) < 0) {
        return;
    }
    while (sceMsgDialogGetStatus() == SCE_COMMON_DIALOG_STATUS_RUNNING) {
        glClearColor(9 / 255.0f, 20 / 255.0f, 44 / 255.0f, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        vglSwapBuffers(GL_TRUE);
        sceDisplayWaitVblankStart();
    }
    sceMsgDialogTerm();
}

void vita_stream_start(int width) {
    picture_width = width;
    const char *setting = getenv("VITA_DRAW");
    drawing = setting == NULL || strcmp(setting, "0") != 0;
    gxr_stop_at_done = 1;
    gxr_object_ids = 1;
    gxr_array_moved = moved;
    gxr_frame_complete = frame_complete;
    if (drawing) {
        start_gl();
        fprintf(stderr, "starting vitaGL: %s\n", (const char *)glGetString(GL_VERSION));
        sceIoMkdir("ux0:/data/skies-game/shaders", 0777);
        gxr_shader_folder = "ux0:/data/skies-game/shaders/";
        gxr_no_compiler = !vita_has_compiler();
    }
    if (getenv("VITA_TIMES") != NULL) {
        gxr_clock = clock_now;
    }
    cull_log_frame = getenv("VITA_CULL_LOG") ? (u32)atoi(getenv("VITA_CULL_LOG")) : 0;
    gxr_cull_off_screen = getenv("VITA_NO_CULL") == NULL; /* draws wholly off screen are left out (draw.c) */
    gxr_init(picture_width, HEIGHT);
    gxr_frame_begin();
}
size_t vita_stream(const uint8_t *data, size_t size, int *done) {
    gxr_draw_done = 0;
    size = gxr_stream(data, size);
    *done = gxr_draw_done;
    return size;
}
