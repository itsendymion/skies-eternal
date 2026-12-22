/* Phase 0, step 4: a triangle through vitaGL, twice. Left: GLSL ES 1.00 shaders, the
 * way a GLES2 GX backend would draw (vitaGL translates GLSL and compiles it on the
 * device with libshacccg.suprx). Right: vitaGL's fixed-function path (glBegin).
 * Writes what happened to ux0:data/skies-phase0/triangle.txt. The screen turns red
 * if the shaders fail to compile or link. START exits. */
#include <vitaGL.h>
#include <psp2/ctrl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <stdio.h>

static FILE *log_file;

static const char *vs_src =
    "attribute vec2 a_pos;\n"
    "attribute vec3 a_color;\n"
    "varying vec3 v_color;\n"
    "void main() { v_color = a_color; gl_Position = vec4(a_pos, 0.0, 1.0); }\n";
static const char *fs_src =
    "precision mediump float;\n"
    "varying vec3 v_color;\n"
    "void main() { gl_FragColor = vec4(v_color, 1.0); }\n";

static GLuint compile(GLenum type, const char *src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    char info[1024] = "";
    glGetShaderInfoLog(s, sizeof info, NULL, info);
    fprintf(log_file, "%s shader: %s %s\n", type == GL_VERTEX_SHADER ? "vertex" : "fragment", ok ? "compiled" : "FAILED", info);
    fflush(log_file);
    return ok ? s : 0;
}

int main(void) {
    sceIoMkdir("ux0:data/skies-phase0", 0777);
    log_file = fopen("ux0:data/skies-phase0/triangle.txt", "w");
    vglInit(0x800000);
    fprintf(log_file, "vglInit done: %s / %s / %s\n", glGetString(GL_VENDOR), glGetString(GL_RENDERER), glGetString(GL_VERSION));
    fflush(log_file);

    GLuint vs = compile(GL_VERTEX_SHADER, vs_src), fs = compile(GL_FRAGMENT_SHADER, fs_src);
    GLuint prog = 0;
    if (vs && fs) {
        prog = glCreateProgram();
        glAttachShader(prog, vs);
        glAttachShader(prog, fs);
        glBindAttribLocation(prog, 0, "a_pos");
        glBindAttribLocation(prog, 1, "a_color");
        glLinkProgram(prog);
        GLint ok = 0;
        glGetProgramiv(prog, GL_LINK_STATUS, &ok);
        fprintf(log_file, "program: %s\n", ok ? "linked" : "FAILED");
        if (!ok) prog = 0;
    }
    fflush(log_file);

    static const float pos[] = {-0.9f, -0.6f, -0.1f, -0.6f, -0.5f, 0.6f};
    static const float col[] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    SceCtrlData pad;
    int frames = 0;
    uint64_t t0 = sceKernelGetProcessTimeWide();
    for (;;) {
        sceCtrlPeekBufferPositive(0, &pad, 1);
        if (pad.buttons & SCE_CTRL_START) break;
        if (prog) glClearColor(0.1f, 0.12f, 0.2f, 1.0f); else glClearColor(0.6f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        if (prog) {
            glUseProgram(prog);
            glEnableVertexAttribArray(0);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, pos);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, col);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glDisableVertexAttribArray(0);
            glDisableVertexAttribArray(1);
            glUseProgram(0);
        }
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glBegin(GL_TRIANGLES);
        glColor3f(1, 1, 0); glVertex3f(0.1f, -0.6f, 0);
        glColor3f(0, 1, 1); glVertex3f(0.9f, -0.6f, 0);
        glColor3f(1, 0, 1); glVertex3f(0.5f, 0.6f, 0);
        glEnd();
        vglSwapBuffers(GL_FALSE);
        if (++frames == 300) {
            double s = (sceKernelGetProcessTimeWide() - t0) / 1e6;
            fprintf(log_file, "300 frames in %.2f s (%.1f fps)\n", s, 300 / s);
            fflush(log_file);
        }
    }
    fclose(log_file);

    sceKernelExitProcess(0);
    return 0;
}
