/* The Vita build links everything: no lookups by name. */
#pragma once
#define RTLD_DEFAULT ((void *)0)
#define RTLD_NOW 0
static inline void *dlopen(const char *path, int mode) { (void)path; (void)mode; return (void *)0; }
static inline void *dlsym(void *library, const char *name) { (void)library; (void)name; return (void *)0; }
