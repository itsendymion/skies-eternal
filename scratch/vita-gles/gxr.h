/*
 * gxr: a small GX renderer on OpenGL ES 2.0, for the PS Vita.
 *
 * It keeps the GameCube's graphics registers (BP, CP, XF) as the game writes them, decodes
 * vertices on the CPU, and makes one GLSL ES 1.00 program for each set-up of the texture
 * environment, lighting and texture coordinates. Draws that change nothing between them go
 * to the GPU as one.
 *
 * The commands come in as the stream aurora's FIFO carries (gxr_stream): GX commands,
 * big-endian, with aurora's own (GX_AURORA, 0x50) for arrays, textures and copies, which
 * name host memory by address. gxr_memory turns such an address into bytes.
 */
#ifndef GXR_H
#define GXR_H
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef int8_t s8;
typedef uint16_t u16;
typedef int16_t s16;
typedef uint32_t u32;
typedef int32_t s32;
typedef uint64_t u64;

/* What a frame cost, reset by gxr_frame_begin. */
typedef struct {
    u32 draws;       /* the game's draw commands */
    u32 batches;     /* GL draw calls */
    u32 vertices;    /* decoded */
    u32 indices;
    u32 programs;    /* program switches */
    u32 uniforms;    /* uniform uploads */
    u32 textures;    /* texture binds */
    u32 decoded;     /* textures decoded and uploaded, and their bytes as uploaded */
    u32 decoded_bytes;
    u32 rasters;     /* blending and depth changes */
    u32 copies;      /* frame-buffer copies */
    u32 gl_time;     /* spent in GL calls, by gxr_clock */
    u32 settle_time; /* ... working out the state a draw needs, textures included */
    u32 vertex_time; /* ... decoding vertices */
    u32 unsupported; /* things met that the renderer skips (each kind is also logged once) */
    u32 quick;       /* batches sent to the Vita's GPU past vitaGL */
    u32 layered;     /* batches drawn as a second layer of the one before */
    u32 found_solid; /* batches solid by the texels they show */
    u32 off_screen;  /* draws left out, every vertex beyond one side of the clip volume */
} gxr_stats;

/* 0 draws every draw, even one wholly off screen (VITA_NO_CULL); 1 leaves those out, the default. */
extern int gxr_cull_off_screen;
extern int gxr_log_culls;

extern gxr_stats gxr_counts;

/* Why batches ended, for tuning: by the sum of 1 program, 2 uniforms, 4 matrices, 8 texture,
 * 16 blending or depth, 32 view. */
typedef struct {
    u32 by[64];
} gxr_breaks_t;
extern gxr_breaks_t gxr_breaks;

/* A clock in microseconds to measure gl_time with, or NULL. */
extern u64 (*gxr_clock)(void);

/* Supplied by the caller: the bytes at a host address the stream names, or NULL. version
 * gets a number that changes when the bytes do. gxr_memory_changed counts every change, so
 * the renderer need only ask again when it has moved. */
const u8 *gxr_memory(u64 address, u32 size, u32 *version);
extern u32 gxr_memory_changed;
extern u32 gxr_draw_seen; /* the draw at hand was tested already, and is not wholly off screen */

/* For a running game. Set: a texture's bytes change when its object's id in the stream does. */
extern int gxr_object_ids;
/* Where to read a texture coordinate array instead, or NULL for where it is. */
extern const u8 *(*gxr_array_moved)(const u8 *data);
/* The stream's command 0x50 0x2000: the frame with this number is complete. */
extern void (*gxr_frame_complete)(u32 number, int shown);
/* Vita: a folder to keep compiled programs in, ending in a slash, or NULL. */
extern const char *gxr_shader_folder;
/* Vita: set where the system's shader compiler (libshacccg.suprx) isn't installed. A program that is neither kept nor
 * brought by the installer is then not made, and what it would draw is left out. */
extern int gxr_no_compiler;
extern u32 gxr_shaders_compiled, gxr_shaders_loaded, gxr_shaders_missing;
/* Drops textures no draw has used for a while, when there are many. At a frame's start. */
void gxr_trim(void);

/* A 640x480 picture drawn at width x height, into a texture of its own. */
int gxr_init(int width, int height);
void gxr_frame_begin(void);             /* clears the picture */
size_t gxr_stream(const u8 *data, size_t size);
extern int gxr_stop_at_done;            /* set: gxr_stream returns after a draw-done, with gxr_draw_done set */
extern int gxr_draw_done;
void gxr_frame_end(void);               /* sends what is still held to GL */
void gxr_show(int x, int y, int width, int height); /* the picture on the frame buffer 0 */
void gxr_read(u8 *rgba);                /* the picture, top row first */
void gxr_forget(void);                  /* drops all textures, before another recording */
unsigned gxr_picture(void);             /* its GL texture; its first row is the top one */
int gxr_program_count(void);

#endif
