/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * What dcaudio needs from the system: UTF-8 paths on Windows too, a folder, threads and
 * a lock, and the number of CPUs.
 */
#pragma once

#include <stddef.h>
#include <stdio.h>

/* fopen and mkdir for a UTF-8 path (Windows converts it to UTF-16 first). */
FILE *dc_fopen(const char *path, const char *mode);
int dc_mkdir(const char *path); /* 0 when made or already there */

int dc_cpu_count(void);

typedef struct DcThread DcThread;
DcThread *dc_thread_start(void (*run)(void *), void *arg);
void dc_thread_join(DcThread *thread);

typedef struct DcLock DcLock;
DcLock *dc_lock_new(void);
void dc_lock(DcLock *lock);
void dc_unlock(DcLock *lock);
void dc_lock_free(DcLock *lock);

/* Seconds since some fixed point. */
double dc_seconds(void);
