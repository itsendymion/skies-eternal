/*
 * The function trace build's records (docs/coverage.md). A build configured with
 * -DSKIES_FUNCTION_TRACE=ON compiles every game function behind a wrapper
 * (tools/coverage/wrap.py, src/prelude/skies_fn_trace.h) that calls in here. Other
 * builds compile this file too; no site ever runs in them, and the options say so.
 *
 * --trace-coverage <file>: every game function that ran, with its call count, the
 *   frames of its first and last call and up to four callers (the game function
 *   running when it was called, or "(host)"). Rewritten every 3,000 frames and at exit,
 *   so a run that is stopped keeps most of it. tools/coverage/report.py reads it.
 * --trace-fn <names>: each call of the named functions (comma-separated; a name, or the
 *   retail address as fn_8001A2B4 or 0x8001A2B4), its arguments, its return value and
 *   its caller, to --trace-fn-log <file> (default trace-fn.txt). --trace-fn-frames A-B
 *   limits it to those frames, --trace-fn-max N to N lines (default 200,000), and
 *   --trace-fn-bytes N adds the first N bytes (up to 256) behind each pointer argument
 *   on the call, and again on the return when the function changed them.
 * --knock-out <names>: skips the named functions' bodies. A function with a result
 *   returns zero, or the value after `=` (`name=1`, written to the result's low bytes).
 *
 * Pointers print as guest addresses (MEM1 at 0x90000000, retail data and functions at
 * their retail addresses, src/game/include/guest.h) where they have one, so they read
 * like Dolphin's; others print as host:<address>.
 */

#include "platform.h"
#include "../prelude/skies_fn_trace.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__APPLE__) || defined(__linux__)
#include <unistd.h>
#define HAVE_PIPE 1
#endif

#define MODULE "skies::coverage"
#define WRITE_EVERY 3000 /* frames between rewrites of the coverage file */
#define DUMP_MAX 256
#define DUMP_DEPTH 32
#define DUMP_PARAMS 16

SkiesFnSite *skies_fn_stack[SKIES_FN_STACK];
int skies_fn_depth;
unsigned int skies_fn_frame;
SkiesFnSite skies_fn_host = {"(host)"};

static SkiesFnSite *sites; /* every site that has run, newest first */
static unsigned int site_count;
static const char *coverage_path;

typedef struct {
    char *name;
    unsigned int address; /* from fn_XXXXXXXX or 0xXXXXXXXX; 0 for a name */
    unsigned int flag;
    unsigned long long value;
    int matched;
} Request;

static Request *requests;
static int request_count;

static FILE *trace_file;
static const char *trace_path = "trace-fn.txt";
static unsigned int trace_from, trace_to = 0xFFFFFFFFu;
static unsigned long trace_lines, trace_max = 200000;
static unsigned int dump_bytes;
static int trace_open; /* traced calls in progress, for the indent */
static int trace_full_noted;
/* Whether the call at each stack depth is being printed, and its pointer bytes. */
static unsigned char printing[SKIES_FN_STACK];
static unsigned char saved[DUMP_DEPTH][DUMP_PARAMS][DUMP_MAX];
static unsigned char saved_ok[DUMP_DEPTH][DUMP_PARAMS];
static char pending[DUMP_PARAMS * (DUMP_MAX * 3 + 64)]; /* dump lines after the call line */
static size_t pending_length;

/* ---------------------------------------------------------------------------- */
/* Options */

static unsigned int parse_address(const char *name) {
    const char *hex = NULL;
    if (strncmp(name, "fn_", 3) == 0) {
        hex = name + 3;
    } else if (strncmp(name, "0x", 2) == 0 || strncmp(name, "0X", 2) == 0) {
        hex = name + 2;
    }
    if (hex == NULL || strlen(hex) != 8) {
        return 0;
    }
    for (int i = 0; i < 8; i++) {
        if (!isxdigit((unsigned char)hex[i])) {
            return 0;
        }
    }
    return (unsigned int)strtoul(hex, NULL, 16);
}

static int add_requests(const char *list, unsigned int flag) {
    const char *p = list;
    while (*p != '\0') {
        const char *end = strchr(p, ',');
        size_t length = end != NULL ? (size_t)(end - p) : strlen(p);
        if (length > 0) {
            Request *r;
            char *eq;
            requests = realloc(requests, sizeof(*requests) * (size_t)(request_count + 1));
            r = &requests[request_count++];
            memset(r, 0, sizeof(*r));
            r->name = malloc(length + 1);
            memcpy(r->name, p, length);
            r->name[length] = '\0';
            r->flag = flag;
            eq = strchr(r->name, '=');
            if (eq != NULL) {
                if (flag != SKIES_FN_KNOCK) {
                    skies_log(SKIES_LOG_ERROR, MODULE, "--trace-fn takes names only, not %s", r->name);
                    return 0;
                }
                *eq = '\0';
                r->value = strtoull(eq + 1, NULL, 0);
            }
            r->address = parse_address(r->name);
        }
        if (end == NULL) {
            break;
        }
        p = end + 1;
    }
    return 1;
}

int skies_trace_coverage_open(const char *path) {
    coverage_path = path;
    return 1;
}

int skies_fn_trace_configure(const char *trace, const char *log, const char *frames, const char *bytes,
                             const char *max, const char *knock) {
    if (trace != NULL && !add_requests(trace, SKIES_FN_TRACE)) {
        return 0;
    }
    if (knock != NULL && !add_requests(knock, SKIES_FN_KNOCK)) {
        return 0;
    }
    if (log != NULL) {
        trace_path = log;
    }
    if (frames != NULL) {
        char *end;
        trace_from = (unsigned int)strtoul(frames, &end, 10);
        if (*end == '-') {
            trace_to = end[1] != '\0' ? (unsigned int)strtoul(end + 1, NULL, 10) : 0xFFFFFFFFu;
        } else {
            skies_log(SKIES_LOG_ERROR, MODULE, "--trace-fn-frames takes FIRST-LAST (or FIRST-), not %s", frames);
            return 0;
        }
    }
    if (bytes != NULL) {
        dump_bytes = (unsigned int)strtoul(bytes, NULL, 0);
        if (dump_bytes > DUMP_MAX) {
            dump_bytes = DUMP_MAX;
        }
    }
    if (max != NULL) {
        trace_max = strtoul(max, NULL, 0);
    }
    if (trace != NULL) {
        trace_file = fopen(trace_path, "w");
        if (trace_file == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s", trace_path);
            return 0;
        }
        fprintf(trace_file, "# --trace-fn %s: frame, > call (arguments) from caller, < return\n", trace);
    }
    return 1;
}

/* ---------------------------------------------------------------------------- */
/* Records */

static int matches(const Request *r, const SkiesFnSite *site) {
    if (r->address != 0 && r->address == site->address) {
        return 1;
    }
    return strcmp(r->name, site->name) == 0;
}

void skies_fn_first(SkiesFnSite *site, SkiesFnSite *caller) {
    site->next = sites;
    sites = site;
    site_count++;
    site->first_frame = skies_fn_frame;
    site->callers[0] = caller;
    for (int i = 0; i < request_count; i++) {
        if (matches(&requests[i], site)) {
            site->flags |= requests[i].flag;
            requests[i].matched = 1;
        }
    }
}

void skies_fn_another_caller(SkiesFnSite *site, SkiesFnSite *caller) {
    for (int i = 1; i < SKIES_FN_CALLERS; i++) {
        if (site->callers[i] == caller) {
            return;
        }
        if (site->callers[i] == NULL) {
            site->callers[i] = caller;
            return;
        }
    }
    site->more_callers = 1;
}

static void write_name(FILE *out, const SkiesFnSite *site) {
    fputs(site->name, out);
}

static void write_coverage(int quiet) {
    FILE *out;
    char temporary[1024];

    if (coverage_path == NULL || sites == NULL) {
        return;
    }
    /* Written beside and renamed over, so a reader never sees half a file. */
    snprintf(temporary, sizeof(temporary), "%s.part", coverage_path);
    out = fopen(temporary, "w");
    if (out == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s", temporary);
        return;
    }
    fprintf(out, "# skies function trace 1, frame %u\n", skies_fn_frame);
    fprintf(out, "# function\taddress\tsource\tcalls\tfirst_frame\tlast_frame\tcallers\n");
    for (const SkiesFnSite *site = sites; site != NULL; site = site->next) {
        write_name(out, site);
        fprintf(out, "\t0x%08X\t%s\t%llu\t%u\t%u\t", site->address, site->source, site->calls, site->first_frame,
                site->last_frame);
        for (int i = 0; i < SKIES_FN_CALLERS && site->callers[i] != NULL; i++) {
            if (i > 0) {
                fputc(',', out);
            }
            write_name(out, site->callers[i]);
        }
        if (site->more_callers) {
            fputs(",+", out);
        }
        fputc('\n', out);
    }
    fclose(out);
    remove(coverage_path);
    if (rename(temporary, coverage_path) != 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot rename %s to %s", temporary, coverage_path);
        return;
    }
    if (!quiet) {
        skies_log(SKIES_LOG_INFO, MODULE, "%u game functions have run; written to %s", site_count, coverage_path);
    }
}

static void finish_requests(void) {
    static int done;
    if (done) {
        return;
    }
    done = 1;
    for (int i = 0; i < request_count; i++) {
        if (!requests[i].matched) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s %s was never called (or is not a game function)",
                      requests[i].flag == SKIES_FN_TRACE ? "--trace-fn" : "--knock-out", requests[i].name);
        }
    }
    for (const SkiesFnSite *site = sites; site != NULL; site = site->next) {
        if (site->flags & SKIES_FN_KNOCK) {
            skies_log(SKIES_LOG_INFO, MODULE, "knocked out %llu calls of %s", site->calls, site->name);
        }
    }
    if (trace_file != NULL) {
        fclose(trace_file);
        trace_file = NULL;
        skies_log(SKIES_LOG_INFO, MODULE, "--trace-fn: %lu lines written to %s", trace_lines, trace_path);
    }
}

/* Called by the VI layer once per presented frame. */
void skies_coverage_frame(unsigned int frame) {
    skies_fn_frame = frame;
    if (frame == 1 && sites == NULL && (request_count > 0 || coverage_path != NULL)) {
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "--trace-coverage, --trace-fn and --knock-out need a build configured with "
                  "-DSKIES_FUNCTION_TRACE=ON (docs/coverage.md); this one has no trace wrappers");
    }
    if (frame % WRITE_EVERY == 0) {
        write_coverage(1);
    }
    if (trace_file != NULL && (frame & 0x3F) == 0) {
        fflush(trace_file);
    }
}

/* At exit, a soft reset or a fatal error. */
void skies_coverage_write(void) {
    write_coverage(0);
    finish_requests();
}

/* ---------------------------------------------------------------------------- */
/* --trace-fn's log */

/* Copies `size` bytes at `address` into `out` without faulting: through a pipe, whose
 * write fails with EFAULT on memory that isn't mapped. Returns 1 when it could. */
static int safe_read(const void *address, unsigned int size, unsigned char *out) {
#ifdef HAVE_PIPE
    static int fds[2] = {-1, -1};
    if (fds[0] < 0 && pipe(fds) != 0) {
        return 0;
    }
    if (write(fds[1], address, size) != (ssize_t)size) {
        return 0;
    }
    return read(fds[0], out, size) == (ssize_t)size;
#else
    (void)address;
    (void)size;
    (void)out;
    return 0;
#endif
}

static int current_printing(void) {
    int depth = skies_fn_depth - 1;
    return depth >= 0 && depth < SKIES_FN_STACK && printing[depth];
}

static void indent(void) {
    fprintf(trace_file, "%u ", skies_fn_frame);
    for (int i = 1; i < trace_open; i++) {
        fputs("  ", trace_file);
    }
}

static void print_pointer(const void *pointer) {
    unsigned int guest;
    if (pointer == NULL) {
        fputs("NULL", trace_file);
        return;
    }
    guest = skies_guest_address_lookup(pointer);
    if (guest != 0) {
        fprintf(trace_file, "0x%08X", guest);
    } else {
        fprintf(trace_file, "host:%p", pointer);
    }
}

static void queue_dump(const char *name, const char *when, const unsigned char *bytes, unsigned int size) {
    int written = snprintf(pending + pending_length, sizeof(pending) - pending_length, "%s@%s", name, when);
    if (written < 0 || (size_t)written >= sizeof(pending) - pending_length) {
        return;
    }
    pending_length += (size_t)written;
    for (unsigned int i = 0; i < size && pending_length + 4 < sizeof(pending); i++) {
        pending_length += (size_t)snprintf(pending + pending_length, sizeof(pending) - pending_length, " %02x", bytes[i]);
    }
    if (pending_length + 2 < sizeof(pending)) {
        pending[pending_length++] = '\n';
        pending[pending_length] = '\0';
    }
}

static void flush_pending(void) {
    const char *line = pending;
    while (pending_length > 0 && *line != '\0') {
        const char *end = strchr(line, '\n');
        indent();
        fputs("    ", trace_file);
        fwrite(line, 1, end != NULL ? (size_t)(end - line) : strlen(line), trace_file);
        fputc('\n', trace_file);
        trace_lines++;
        if (end == NULL) {
            break;
        }
        line = end + 1;
    }
    pending_length = 0;
    pending[0] = '\0';
}

void skies_fn_args_begin(SkiesFnSite *site) {
    int depth = skies_fn_depth - 1;
    int print = trace_file != NULL && skies_fn_frame >= trace_from && skies_fn_frame <= trace_to;

    if (print && trace_lines >= trace_max) {
        print = 0;
        if (!trace_full_noted) {
            trace_full_noted = 1;
            fprintf(trace_file, "# stopped at %lu lines (--trace-fn-max)\n", trace_max);
            skies_log(SKIES_LOG_WARNING, MODULE, "--trace-fn stopped at %lu lines (--trace-fn-max)", trace_max);
        }
    }
    if (depth >= 0 && depth < SKIES_FN_STACK) {
        printing[depth] = (unsigned char)print;
    }
    if (!print) {
        return;
    }
    trace_open++;
    pending_length = 0;
    indent();
    fprintf(trace_file, "> %s(", site->name);
}

void skies_fn_put(SkiesFnSite *site, int index, int type_class, unsigned long size, const void *value, int after) {
    const char *name = index >= 0 && index < site->param_count ? site->params[index] : "result";
    int slot = trace_open - 1;

    if (!current_printing()) {
        return;
    }
    if (after) {
        /* On the return (its line is written, so trace_open is already one less):
         * pointer bytes the call changed. */
        const void *pointer;
        unsigned char now[DUMP_MAX];
        slot = trace_open;
        if (type_class != 5 || dump_bytes == 0 || index >= DUMP_PARAMS || slot < 0 || slot >= DUMP_DEPTH ||
            !saved_ok[slot][index]) {
            return;
        }
        memcpy(&pointer, value, sizeof(pointer));
        if (safe_read(pointer, dump_bytes, now) && memcmp(now, saved[slot][index], dump_bytes) != 0) {
            queue_dump(name, "after", now, dump_bytes);
            trace_open++;
            flush_pending();
            trace_open--;
        }
        return;
    }
    if (index > 0) {
        fputs(", ", trace_file);
    }
    if (index >= 0) {
        fprintf(trace_file, "%s=", name);
    }
    switch (type_class) {
    case 1: /* integer */
    case 2: /* char */
    case 3: /* enum */
    case 4: /* bool */ {
        unsigned long long bits = 0;
        long long sign;
        memcpy(&bits, value, size < sizeof(bits) ? size : sizeof(bits)); /* little-endian host */
        sign = size < 8 ? (long long)(bits << (64 - 8 * size)) >> (64 - 8 * size) : (long long)bits;
        if (sign >= -1024 && sign <= 4096) {
            fprintf(trace_file, "%lld", sign);
        } else {
            fprintf(trace_file, "0x%llx", size < 8 ? bits & ((1ull << (8 * size)) - 1) : bits);
        }
        break;
    }
    case 8: /* real */
        if (size == sizeof(float)) {
            float f;
            memcpy(&f, value, sizeof(f));
            fprintf(trace_file, "%g", (double)f);
        } else {
            double d;
            memcpy(&d, value, sizeof(d));
            fprintf(trace_file, "%g", d);
        }
        break;
    case 5: /* pointer */ {
        const void *pointer;
        memcpy(&pointer, value, sizeof(pointer));
        print_pointer(pointer);
        if (dump_bytes > 0 && pointer != NULL && index >= 0 && index < DUMP_PARAMS && slot >= 0 && slot < DUMP_DEPTH) {
            saved_ok[slot][index] = (unsigned char)safe_read(pointer, dump_bytes, saved[slot][index]);
            if (saved_ok[slot][index]) {
                queue_dump(name, "", saved[slot][index], dump_bytes);
            }
        } else if (index >= 0 && index < DUMP_PARAMS && slot >= 0 && slot < DUMP_DEPTH) {
            saved_ok[slot][index] = 0;
        }
        break;
    }
    default: {
        const unsigned char *bytes = value;
        fprintf(trace_file, "{%lu bytes:", size);
        for (unsigned long i = 0; i < size && i < 32; i++) {
            fprintf(trace_file, " %02x", bytes[i]);
        }
        fputs(size > 32 ? " ...}" : "}", trace_file);
        break;
    }
    }
}

void skies_fn_args_end(SkiesFnSite *site) {
    int depth = skies_fn_depth - 2; /* the caller's slot */
    if (!current_printing()) {
        return;
    }
    fputs(") from ", trace_file);
    fputs(depth >= 0 && depth < SKIES_FN_STACK ? skies_fn_stack[depth]->name : skies_fn_host.name, trace_file);
    if (site->flags & SKIES_FN_KNOCK) {
        fputs(" [knocked out]", trace_file);
    }
    fputc('\n', trace_file);
    trace_lines++;
    flush_pending();
}

void skies_fn_return_begin(SkiesFnSite *site, unsigned int flags) {
    (void)flags;
    if (!current_printing()) {
        return;
    }
    indent();
    fprintf(trace_file, "< %s = ", site->name);
}

void skies_fn_return_end(SkiesFnSite *site) {
    (void)site;
    if (!current_printing()) {
        return;
    }
    fputc('\n', trace_file);
    trace_lines++;
    trace_open--;
}

void skies_fn_return_void(SkiesFnSite *site, unsigned int flags) {
    (void)flags;
    if (!current_printing()) {
        return;
    }
    indent();
    fprintf(trace_file, "< %s\n", site->name);
    trace_lines++;
    trace_open--;
}

void skies_fn_knock_value(SkiesFnSite *site, void *result, unsigned long size) {
    unsigned long long value = 0;
    memset(result, 0, size);
    for (int i = 0; i < request_count; i++) {
        if (requests[i].flag == SKIES_FN_KNOCK && matches(&requests[i], site)) {
            value = requests[i].value;
        }
    }
    memcpy(result, &value, size < sizeof(value) ? size : sizeof(value)); /* little-endian host */
}
