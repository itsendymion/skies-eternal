/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * The system calls dcaudio needs (util.h), for Windows and for the POSIX systems (macOS,
 * Linux, Android).
 */
#include "util.h"

#include <stdlib.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <direct.h>
#include <windows.h>

static wchar_t *widen(const char *text) {
    int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
    wchar_t *wide = n > 0 ? malloc(sizeof(wchar_t) * n) : NULL;
    if (wide != NULL) {
        MultiByteToWideChar(CP_UTF8, 0, text, -1, wide, n);
    }
    return wide;
}

FILE *dc_fopen(const char *path, const char *mode) {
    wchar_t *wpath = widen(path), *wmode = widen(mode);
    FILE *f = wpath != NULL && wmode != NULL ? _wfopen(wpath, wmode) : NULL;
    free(wpath);
    free(wmode);
    return f;
}

int dc_mkdir(const char *path) {
    wchar_t *wpath = widen(path);
    int ok = wpath != NULL && (CreateDirectoryW(wpath, NULL) || GetLastError() == ERROR_ALREADY_EXISTS);
    free(wpath);
    return ok ? 0 : -1;
}

int dc_cpu_count(void) {
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return (int)info.dwNumberOfProcessors;
}

struct DcThread {
    HANDLE handle;
    void (*run)(void *);
    void *arg;
};

static DWORD WINAPI thread_main(LPVOID data) {
    DcThread *thread = data;
    thread->run(thread->arg);
    return 0;
}

DcThread *dc_thread_start(void (*run)(void *), void *arg) {
    DcThread *thread = calloc(1, sizeof *thread);
    thread->run = run;
    thread->arg = arg;
    thread->handle = CreateThread(NULL, 0, thread_main, thread, 0, NULL);
    if (thread->handle == NULL) {
        free(thread);
        return NULL;
    }
    return thread;
}

void dc_thread_join(DcThread *thread) {
    WaitForSingleObject(thread->handle, INFINITE);
    CloseHandle(thread->handle);
    free(thread);
}

struct DcLock {
    CRITICAL_SECTION section;
};

DcLock *dc_lock_new(void) {
    DcLock *lock = calloc(1, sizeof *lock);
    InitializeCriticalSection(&lock->section);
    return lock;
}
void dc_lock(DcLock *lock) { EnterCriticalSection(&lock->section); }
void dc_unlock(DcLock *lock) { LeaveCriticalSection(&lock->section); }
void dc_lock_free(DcLock *lock) {
    DeleteCriticalSection(&lock->section);
    free(lock);
}

double dc_seconds(void) {
    LARGE_INTEGER now, rate;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&rate);
    return (double)now.QuadPart / (double)rate.QuadPart;
}

#else
#include <errno.h>
#include <pthread.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

FILE *dc_fopen(const char *path, const char *mode) { return fopen(path, mode); }

int dc_mkdir(const char *path) { return mkdir(path, 0755) == 0 || errno == EEXIST ? 0 : -1; }

int dc_cpu_count(void) {
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (int)n : 1;
}

struct DcThread {
    pthread_t id;
    void (*run)(void *);
    void *arg;
};

static void *thread_main(void *data) {
    DcThread *thread = data;
    thread->run(thread->arg);
    return NULL;
}

DcThread *dc_thread_start(void (*run)(void *), void *arg) {
    DcThread *thread = calloc(1, sizeof *thread);
    pthread_attr_t attr;
    thread->run = run;
    thread->arg = arg;
    /* The loop search's FFT buffers are on the heap; 1 MB of stack is plenty, but
     * musl and Android give threads less than glibc, so ask. */
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 1 << 20);
    if (pthread_create(&thread->id, &attr, thread_main, thread) != 0) {
        pthread_attr_destroy(&attr);
        free(thread);
        return NULL;
    }
    pthread_attr_destroy(&attr);
    return thread;
}

void dc_thread_join(DcThread *thread) {
    pthread_join(thread->id, NULL);
    free(thread);
}

struct DcLock {
    pthread_mutex_t mutex;
};

DcLock *dc_lock_new(void) {
    DcLock *lock = calloc(1, sizeof *lock);
    pthread_mutex_init(&lock->mutex, NULL);
    return lock;
}
void dc_lock(DcLock *lock) { pthread_mutex_lock(&lock->mutex); }
void dc_unlock(DcLock *lock) { pthread_mutex_unlock(&lock->mutex); }
void dc_lock_free(DcLock *lock) {
    pthread_mutex_destroy(&lock->mutex);
    free(lock);
}

double dc_seconds(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (double)now.tv_sec + (double)now.tv_nsec / 1e9;
}
#endif
