/* The part of SDL the port's runtime and aurora's GameCube layer call, on the Vita's kernel and
 * newlib: time, atomics, locks, threads, timers and files. SDL's own headers declare it. */
#include <SDL3/SDL.h>

#include <errno.h>
#include <malloc.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

/* --------------------------------------------------------------------------- errors */
static char error_text[256];
bool SDL_SetError(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(error_text, sizeof(error_text), fmt, args);
    va_end(args);
    return false;
}
const char *SDL_GetError(void) { return error_text; }

/* --------------------------------------------------------------------------- time */
Uint64 SDL_GetTicksNS(void) {
    static Uint64 start;
    const Uint64 now = sceKernelGetProcessTimeWide();
    if (start == 0) {
        start = now - 1;
    }
    return (now - start) * 1000;
}
void SDL_DelayNS(Uint64 ns) { sceKernelDelayThread((SceUInt)((ns + 999) / 1000)); }
void SDL_DelayPrecise(Uint64 ns) { SDL_DelayNS(ns); }
void SDL_Delay(Uint32 ms) { SDL_DelayNS((Uint64)ms * 1000000); }
int timespec_get(struct timespec *now, int base) { return clock_gettime(CLOCK_REALTIME, now) == 0 ? base : 0; }

/* --------------------------------------------------------------------------- atomics */
int SDL_GetAtomicInt(SDL_AtomicInt *a) { return __atomic_load_n(&a->value, __ATOMIC_SEQ_CST); }
int SDL_SetAtomicInt(SDL_AtomicInt *a, int v) { return __atomic_exchange_n(&a->value, v, __ATOMIC_SEQ_CST); }
int SDL_AddAtomicInt(SDL_AtomicInt *a, int v) { return __atomic_fetch_add(&a->value, v, __ATOMIC_SEQ_CST); }
bool SDL_CompareAndSwapAtomicInt(SDL_AtomicInt *a, int from, int to) {
    return __atomic_compare_exchange_n(&a->value, &from, to, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}
void SDL_LockSpinlock(SDL_SpinLock *lock) {
    while (__atomic_exchange_n(lock, 1, __ATOMIC_ACQUIRE) != 0) {
        sceKernelDelayThread(10); /* a lower-priority thread on this core may hold it */
    }
}
void SDL_UnlockSpinlock(SDL_SpinLock *lock) { __atomic_store_n(lock, 0, __ATOMIC_RELEASE); }

/* --------------------------------------------------------------------------- locks */
struct SDL_Mutex { pthread_mutex_t m; };
struct SDL_Condition { pthread_cond_t c; };
SDL_Mutex *SDL_CreateMutex(void) {
    SDL_Mutex *mutex = calloc(1, sizeof(*mutex));
    pthread_mutexattr_t kind;
    pthread_mutexattr_init(&kind);
    pthread_mutexattr_settype(&kind, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&mutex->m, &kind);
    return mutex;
}
void SDL_LockMutex(SDL_Mutex *mutex) { if (mutex != NULL) pthread_mutex_lock(&mutex->m); }
void SDL_UnlockMutex(SDL_Mutex *mutex) { if (mutex != NULL) pthread_mutex_unlock(&mutex->m); }
SDL_Condition *SDL_CreateCondition(void) {
    SDL_Condition *condition = calloc(1, sizeof(*condition));
    pthread_cond_init(&condition->c, NULL);
    return condition;
}
void SDL_SignalCondition(SDL_Condition *c) { pthread_cond_signal(&c->c); }
void SDL_BroadcastCondition(SDL_Condition *c) { pthread_cond_broadcast(&c->c); }
void SDL_WaitCondition(SDL_Condition *c, SDL_Mutex *m) { pthread_cond_wait(&c->c, &m->m); }
bool SDL_WaitConditionTimeout(SDL_Condition *c, SDL_Mutex *m, Sint32 ms) {
    struct timespec until;
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_nsec += (long)(ms % 1000) * 1000000;
    until.tv_sec += ms / 1000 + until.tv_nsec / 1000000000;
    until.tv_nsec %= 1000000000;
    return pthread_cond_timedwait(&c->c, &m->m, &until) == 0;
}
bool SDL_ShouldInit(SDL_InitState *state) {
    return SDL_CompareAndSwapAtomicInt(&state->status, SDL_INIT_STATUS_UNINITIALIZED, SDL_INIT_STATUS_INITIALIZING);
}
void SDL_SetInitialized(SDL_InitState *state, bool initialized) {
    SDL_SetAtomicInt(&state->status, initialized ? SDL_INIT_STATUS_INITIALIZED : SDL_INIT_STATUS_UNINITIALIZED);
}

/* --------------------------------------------------------------------------- threads, on the third core */
typedef struct { SDL_ThreadFunction run; void *data; } Start;
static int thread_main(SceSize size, void *arguments) {
    Start start = *(Start *)arguments;
    (void)size;
    start.run(start.data);
    return sceKernelExitDeleteThread(0);
}
static SceUID thread_start(SDL_ThreadFunction run, const char *name, void *data) {
    Start start = {run, data};
    const SceUID id = sceKernelCreateThread(name, thread_main, 0x10000100 - 10, 256 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL);
    if (id >= 0) {
        sceKernelStartThread(id, sizeof(start), &start);
    }
    return id;
}
SDL_Thread *SDL_CreateThreadRuntime(SDL_ThreadFunction run, const char *name, void *data, SDL_FunctionPointer begin,
                                    SDL_FunctionPointer end) {
    const SceUID id = thread_start(run, name, data);
    (void)begin, (void)end;
    return id >= 0 ? (SDL_Thread *)(uintptr_t)id : NULL;
}
bool SDL_SetCurrentThreadPriority(SDL_ThreadPriority priority) { (void)priority; return true; }

typedef struct { SDL_NSTimerCallback tick; void *data; Uint64 interval; volatile int stop; SDL_TimerID id; } Timer;
static Timer *timers[8];
static int SDLCALL timer_main(void *data) {
    Timer *timer = data;
    Uint64 wait = timer->interval;
    while (!timer->stop && wait != 0) {
        SDL_DelayNS(wait);
        if (!timer->stop) {
            wait = timer->tick(timer->data, timer->id, wait);
        }
    }
    timers[timer->id - 1] = NULL;
    free(timer);
    return 0;
}
SDL_TimerID SDL_AddTimerNS(Uint64 interval, SDL_NSTimerCallback tick, void *data) {
    for (Uint32 i = 0; i < 8; i++) {
        if (timers[i] == NULL) {
            Timer *timer = calloc(1, sizeof(*timer));
            *timer = (Timer){tick, data, interval, 0, i + 1};
            timers[i] = timer;
            if (thread_start(timer_main, "timer", timer) >= 0) {
                return i + 1;
            }
            timers[i] = NULL;
            free(timer);
            break;
        }
    }
    SDL_SetError("no timer");
    return 0;
}
bool SDL_RemoveTimer(SDL_TimerID id) {
    if (id == 0 || id > 8 || timers[id - 1] == NULL) {
        return false;
    }
    timers[id - 1]->stop = 1;
    return true;
}

/* --------------------------------------------------------------------------- files */
struct SDL_IOStream { SceUID fd; Sint64 at, size; SDL_IOStatus status; bool append; int flags; char path[256]; };

/* A path as the kernel takes it: one without a device is in the app's data folder. */
static const char *full(const char *path, char *room, size_t size) {
    if (strchr(path, ':') != NULL) {
        return path;
    }
    snprintf(room, size, "ux0:/data/skies-game/%s", path);
    return room;
}
SDL_IOStream *SDL_IOFromFile(const char *file, const char *mode) {
    char room[512];
    const bool plus = strchr(mode, '+') != NULL;
    int flags = mode[0] == 'r' ? (plus ? SCE_O_RDWR : SCE_O_RDONLY)
              : mode[0] == 'w' ? (plus ? SCE_O_RDWR : SCE_O_WRONLY) | SCE_O_CREAT | SCE_O_TRUNC
                               : (plus ? SCE_O_RDWR : SCE_O_WRONLY) | SCE_O_CREAT;
    const SceUID fd = sceIoOpen(full(file, room, sizeof(room)), flags, 0777);
    SDL_IOStream *io;
    if (fd < 0) {
        SDL_SetError("%s: 0x%08x", file, (unsigned)fd);
        return NULL;
    }
    io = calloc(1, sizeof(*io));
    io->fd = fd;
    io->flags = flags & ~(SCE_O_CREAT | SCE_O_TRUNC);
    snprintf(io->path, sizeof(io->path), "%s", full(file, room, sizeof(room)));
    io->size = sceIoLseek(fd, 0, SCE_SEEK_END);
    io->append = mode[0] == 'a';
    io->at = io->append ? io->size : 0;
    return io;
}
bool SDL_CloseIO(SDL_IOStream *io) {
    const bool good = io != NULL && sceIoClose(io->fd) >= 0;
    free(io);
    return good;
}
Sint64 SDL_GetIOSize(SDL_IOStream *io) { return io->size; }
SDL_IOStatus SDL_GetIOStatus(SDL_IOStream *io) { return io->status; }
bool SDL_FlushIO(SDL_IOStream *io) { return sceIoSyncByFd(io->fd, 0) >= 0; }
Sint64 SDL_SeekIO(SDL_IOStream *io, Sint64 offset, SDL_IOWhence whence) {
    const Sint64 at = offset + (whence == SDL_IO_SEEK_CUR ? io->at : whence == SDL_IO_SEEK_END ? io->size : 0);
    if (at < 0) {
        SDL_SetError("seek before the start");
        return -1;
    }
    io->at = at;
    return at;
}
/* A file kept open (the disc, all through the game) may be lost when the card goes away, as it may in the Vita's
 * sleep: opened again by its path, for up to ten seconds, since the card may come back later than the game.
 * VITA_LOSE_FILES=n closes the file under every nth read, to test this. */
static bool opened_again(SDL_IOStream *io, int error) {
    sceIoClose(io->fd);
    for (int i = 0; i < 100; i++) {
        const SceUID fd = sceIoOpen(io->path, io->flags, 0777);
        if (fd >= 0) {
            io->fd = fd;
            fprintf(stderr, "%s was lost (0x%08x) and is open again after %d tries\n", io->path, (unsigned)error, i + 1);
            return true;
        }
        sceKernelDelayThread(100000);
    }
    fprintf(stderr, "%s was lost (0x%08x) and does not open again\n", io->path, (unsigned)error);
    return false;
}
static void lose(SDL_IOStream *io) {
    static int every = -1;
    static unsigned reads;
    if (every < 0) {
        every = getenv("VITA_LOSE_FILES") != NULL ? atoi(getenv("VITA_LOSE_FILES")) : 0;
    }
    if (every > 0 && ++reads % (unsigned)every == 0) {
        sceIoClose(io->fd);
    }
}
size_t SDL_ReadIO(SDL_IOStream *io, void *data, size_t size) {
    lose(io);
    int got = sceIoPread(io->fd, data, size, io->at);
    if (got < 0 && opened_again(io, got)) {
        got = sceIoPread(io->fd, data, size, io->at);
    }
    io->status = got < 0 ? SDL_IO_STATUS_ERROR : (size_t)got < size ? SDL_IO_STATUS_EOF : SDL_IO_STATUS_READY;
    if (got <= 0) {
        return 0;
    }
    io->at += got;
    return (size_t)got;
}
size_t SDL_WriteIO(SDL_IOStream *io, const void *data, size_t size) {
    int put = sceIoPwrite(io->fd, data, size, io->at);
    if (put < 0 && opened_again(io, put)) {
        put = sceIoPwrite(io->fd, data, size, io->at);
    }
    if (put <= 0) {
        io->status = SDL_IO_STATUS_ERROR;
        return 0;
    }
    io->at += put;
    io->size = io->at > io->size ? io->at : io->size;
    return (size_t)put;
}
void *SDL_LoadFile(const char *file, size_t *size) {
    SDL_IOStream *io = SDL_IOFromFile(file, "rb");
    char *data = NULL;
    if (io != NULL) {
        data = malloc((size_t)io->size + 1);
        if (data != NULL) {
            const size_t got = SDL_ReadIO(io, data, (size_t)io->size);
            data[got] = 0;
            if (size != NULL) {
                *size = got;
            }
        }
        SDL_CloseIO(io);
    }
    return data;
}
bool SDL_CreateDirectory(const char *path) {
    char room[512], part[512];
    size_t i;
    path = full(path, room, sizeof(room));
    for (i = 0; path[i] != 0 && i < sizeof(part) - 1; i++) {
        part[i] = path[i];
        if (path[i] == '/' && i > 0 && path[i - 1] != ':') {
            part[i] = 0;
            sceIoMkdir(part, 0777);
            part[i] = '/';
        }
    }
    part[i] = 0;
    sceIoMkdir(part, 0777);
    return SDL_GetPathInfo(part, NULL) ? true : SDL_SetError("cannot make %s", path);
}
bool SDL_GetPathInfo(const char *path, SDL_PathInfo *info) {
    char room[512];
    SceIoStat stat;
    memset(&stat, 0, sizeof(stat));
    if (info != NULL) {
        memset(info, 0, sizeof(*info));
    }
    if (sceIoGetstat(full(path, room, sizeof(room)), &stat) < 0) {
        return SDL_SetError("no %s", path);
    }
    if (info != NULL) {
        info->type = SCE_S_ISDIR(stat.st_mode) ? SDL_PATHTYPE_DIRECTORY : SDL_PATHTYPE_FILE;
        info->size = (Uint64)stat.st_size;
    }
    return true;
}
bool SDL_RemovePath(const char *path) {
    char room[512];
    path = full(path, room, sizeof(room));
    return sceIoRemove(path) >= 0 || sceIoRmdir(path) >= 0 || !SDL_GetPathInfo(path, NULL);
}
bool SDL_RenamePath(const char *from, const char *to) {
    char a[512], b[512];
    to = full(to, b, sizeof(b));
    sceIoRemove(to); /* the kernel refuses to replace a file */
    return sceIoRename(full(from, a, sizeof(a)), to) >= 0 ? true : SDL_SetError("cannot rename %s", from);
}
char *SDL_GetPrefPath(const char *org, const char *app) { (void)org, (void)app; return strdup("ux0:/data/skies-game/"); }

/* --------------------------------------------------------------------------- the rest */
void SDL_free(void *p) { free(p); }
const char *SDL_getenv(const char *name) { return getenv(name); }
size_t SDL_strlen(const char *s) { return strlen(s); }
char *SDL_strdup(const char *s) { return strdup(s); }
Uint32 SDL_rand_bits(void) { return (Uint32)rand() << 16 ^ (Uint32)rand(); }
bool SDL_SetHint(const char *name, const char *value) { (void)name, (void)value; return true; }
extern int vita_someone_plays;                      /* main_vita.c */
extern void vita_show_message(const char *message); /* stream_vita.c */
bool SDL_ShowSimpleMessageBox(SDL_MessageBoxFlags flags, const char *title, const char *message, SDL_Window *window) {
    (void)flags, (void)window;
    fprintf(stderr, "%s: %s\n", title, message);
    if (vita_someone_plays) { /* a test has nobody to press the button */
        vita_show_message(message);
    }
    return true;
}

/* No window, and no sound device yet (dc_music.cpp streams its own). */
SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window *w) { (void)w; return 0; }
bool SDL_GetDisplayUsableBounds(SDL_DisplayID d, SDL_Rect *r) { (void)d, (void)r; return false; }
bool SDL_GetWindowBordersSize(SDL_Window *w, int *a, int *b, int *c, int *d) { (void)w, (void)a, (void)b, (void)c, (void)d; return false; }
SDL_WindowFlags SDL_GetWindowFlags(SDL_Window *w) { (void)w; return SDL_WINDOW_FULLSCREEN; }
bool SDL_GetWindowSize(SDL_Window *w, int *a, int *b) { (void)w; *a = 960, *b = 544; return true; }
bool SDL_SetWindowFullscreen(SDL_Window *w, bool on) { (void)w, (void)on; return true; }
bool SDL_SetWindowPosition(SDL_Window *w, int x, int y) { (void)w, (void)x, (void)y; return true; }
bool SDL_SetWindowSize(SDL_Window *w, int x, int y) { (void)w, (void)x, (void)y; return true; }
SDL_AudioStream *SDL_CreateAudioStream(const SDL_AudioSpec *a, const SDL_AudioSpec *b) { (void)a, (void)b; return NULL; }
bool SDL_BindAudioStream(SDL_AudioDeviceID d, SDL_AudioStream *s) { (void)d, (void)s; return false; }
void SDL_DestroyAudioStream(SDL_AudioStream *s) { (void)s; }
bool SDL_PutAudioStreamData(SDL_AudioStream *s, const void *p, int n) { (void)s, (void)p, (void)n; return false; }
bool SDL_SetAudioStreamFrequencyRatio(SDL_AudioStream *s, float r) { (void)s, (void)r; return false; }
