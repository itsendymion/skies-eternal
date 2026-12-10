/*
 * The function trace build (-DSKIES_FUNCTION_TRACE=ON, docs/coverage.md): force-included
 * into every game unit, whose functions tools/coverage/wrap.py has wrapped. Each wrapper
 * keeps a SkiesFnSite and calls skies_fn_enter and skies_fn_leave around the original
 * body; src/devtools/coverage.c keeps the records and writes them.
 *
 * The game runs on one thread (interrupts are delivered by polling, src/host/interrupts.c),
 * so the counters and the stack of running functions are plain globals.
 */
#ifndef SKIES_FN_TRACE_H
#define SKIES_FN_TRACE_H

#define SKIES_FN_TRACE 1u /* --trace-fn: log this call */
#define SKIES_FN_KNOCK 2u /* --knock-out: skip the body */
#define SKIES_FN_CALLERS 4
#define SKIES_FN_STACK 512

typedef struct SkiesFnSite {
    const char *name;
    const char *source;  /* relative to the checkout */
    unsigned int address; /* retail address, from the marker above it; 0 when unknown */
    int param_count;
    const char *const *params;
    /* Filled at run time. */
    unsigned int flags; /* SKIES_FN_*, settled at the first call */
    unsigned int first_frame;
    unsigned int last_frame;
    unsigned char more_callers; /* more distinct callers than callers[] holds */
    unsigned long long calls;
    struct SkiesFnSite *callers[SKIES_FN_CALLERS]; /* distinct, in order of first call */
    struct SkiesFnSite *next;                      /* every site that has run */
} SkiesFnSite;

extern SkiesFnSite *skies_fn_stack[SKIES_FN_STACK];
extern int skies_fn_depth;
extern unsigned int skies_fn_frame; /* the presented frame count, set by the VI layer */
extern SkiesFnSite skies_fn_host;   /* the caller of a function host code called */

void skies_fn_first(SkiesFnSite *site, SkiesFnSite *caller);
void skies_fn_another_caller(SkiesFnSite *site, SkiesFnSite *caller);

static inline unsigned int skies_fn_enter(SkiesFnSite *site) {
    SkiesFnSite *caller = skies_fn_depth > 0 ? skies_fn_stack[(skies_fn_depth > SKIES_FN_STACK ? SKIES_FN_STACK : skies_fn_depth) - 1]
                                             : &skies_fn_host;
    if (__builtin_expect(site->calls++ == 0, 0)) {
        skies_fn_first(site, caller);
    } else if (site->callers[0] != caller) {
        skies_fn_another_caller(site, caller);
    }
    site->last_frame = skies_fn_frame;
    if (skies_fn_depth < SKIES_FN_STACK) {
        skies_fn_stack[skies_fn_depth] = site;
    }
    skies_fn_depth++;
    return site->flags;
}

static inline void skies_fn_leave(SkiesFnSite *site) {
    (void)site;
    skies_fn_depth--;
}

/* --trace-fn's log: a call line, then a return line. A value is printed from its type
 * class (__builtin_classify_type), its size and its bytes, so one entry point serves
 * every parameter type. */
void skies_fn_args_begin(SkiesFnSite *site);
void skies_fn_put(SkiesFnSite *site, int index, int type_class, unsigned long size, const void *value, int after);
void skies_fn_args_end(SkiesFnSite *site);
void skies_fn_return_begin(SkiesFnSite *site, unsigned int flags);
void skies_fn_return_end(SkiesFnSite *site);
void skies_fn_return_void(SkiesFnSite *site, unsigned int flags);
void skies_fn_knock_value(SkiesFnSite *site, void *result, unsigned long size);

#endif
