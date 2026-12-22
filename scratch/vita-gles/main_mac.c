/* Plays recorded frames through gxr on the Mac, without a window.
 *   play FILE.gxr OUT.ppm [WIDTH HEIGHT]   writes the last frame's picture and its counts */
#define GL_SILENCE_DEPRECATION
#include "gl.h"
#include "recording.h"

#include <OpenGL/OpenGL.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static u64 nanoseconds(void) { return clock_gettime_nsec_np(CLOCK_UPTIME_RAW); }

int main(int argc, char **argv) {
    const CGLPixelFormatAttribute wanted[] = {kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)kCGLOGLPVersion_GL4_Core,
                                              kCGLPFAAccelerated, kCGLPFAColorSize, 24, 0};
    CGLPixelFormatObj format;
    CGLContextObj context;
    GLint n;
    GLuint array;
    const int width = argc > 4 ? atoi(argv[3]) : 640, height = argc > 4 ? atoi(argv[4]) : 480;
    int frame, last = 0, i, rounds = getenv("GXR_ROUNDS") ? atoi(getenv("GXR_ROUNDS")) : 0;
    u8 *pixels;
    FILE *out;
    GLenum error;
    if (argc < 3 || CGLChoosePixelFormat(wanted, &format, &n) != 0 || CGLCreateContext(format, NULL, &context) != 0) {
        fprintf(stderr, "usage: play FILE.gxr OUT.ppm [WIDTH HEIGHT]\n");
        return 2;
    }
    CGLSetCurrentContext(context);
    glGenVertexArrays(1, &array); /* the core profile wants one; ES 2.0 has none */
    glBindVertexArray(array);
    gxr_init(width, height);
    if (getenv("GXR_BEFORE") != NULL && recording_open(getenv("GXR_BEFORE"))) { /* another first, as the Vita app does */
        while (recording_next_frame() != 0) {
        }
        for (i = 0; i < 5; i++) {
            recording_replay();
            gxr_show(0, 0, 64, 64);
        }
        recording_close();
        gxr_forget();
    }
    if (!recording_open(argv[1])) {
        fprintf(stderr, "cannot read %s\n", argv[1]);
        return 1;
    }
    while ((frame = recording_next_frame()) != 0) {
        last = frame;

        printf("frame %d: %u draws in %u batches, %u vertices, %u triangles, %d programs (%u switches), %u uniforms, %u binds, "
               "%u textures decoded (%u KB), %u copies, %u unsupported, %u layered\n",
               frame, gxr_counts.draws, gxr_counts.batches, gxr_counts.vertices, gxr_counts.indices / 3, gxr_program_count(),
               gxr_counts.programs, gxr_counts.uniforms, gxr_counts.textures, gxr_counts.decoded,
               gxr_counts.decoded_bytes / 1024, gxr_counts.copies, gxr_counts.unsupported, gxr_counts.layered);
    }
    if (getenv("GXR_BREAKS") != NULL) {
        printf("batches ended by (1 program, 2 uniforms, 4 matrices, 8 texture, 16 blending, 32 view):");
        for (i = 0; i < 64; i++) {
            if (gxr_breaks.by[i] != 0) {
                printf(" %d:%u", i, gxr_breaks.by[i]);
            }
        }
        printf("\n");
    }
    for (i = 0; i < (getenv("GXR_REPLAY") ? atoi(getenv("GXR_REPLAY")) : 0); i++) {
        recording_replay(); /* the last frame over and over, as the Vita app does */
    }
    while ((error = glGetError()) != 0) {
        fprintf(stderr, "GL error 0x%x\n", error);
    }
    pixels = malloc((size_t)width * (size_t)height * 4);
    gxr_read(pixels);
    out = fopen(argv[2], "wb");
    fprintf(out, "P6\n%d %d\n255\n", width, height);
    for (i = 0; i < width * height; i++) {
        fwrite(pixels + i * 4, 1, 3, out);
    }
    fclose(out);
    if (rounds > 0) { /* the cost on the CPU of decoding and sending it, again and again */
        const clock_t start = clock();
        double gl = 0.0, whole;
        int frames = 0;
        u64 start_of_own;
        gxr_clock = nanoseconds;
        for (i = 0; i < rounds; i++) {
            recording_rewind();
            while (recording_next_frame() != 0) {
                frames++;
                gl += gxr_counts.gl_time / 1e6;
            }
        }
        whole = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC / frames;
        printf("%.3f ms a frame of the processor's, all threads; %.3f ms in GL calls\n", whole, gl / frames);
        recording_rewind(); /* to the second frame, which replays with its textures there already */
        recording_next_frame();
        recording_next_frame();
        start_of_own = nanoseconds();
        for (i = 0, gl = 0.0, frames = 0; i < rounds; i++, frames++) {
            recording_replay();
            gl += gxr_counts.gl_time / 1e6;
        }
        printf("%.3f ms a frame in gxr itself\n", ((double)(nanoseconds() - start_of_own) / 1e6 - gl) / frames);
    }
    return last == 0;
}
