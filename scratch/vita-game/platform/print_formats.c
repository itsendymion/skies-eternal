/* The Vita's C library was built without C99's print sizes: after %zu it takes the next argument's place too, so
 * "%zu changes from %s" reads the count as a string (a data abort; Vita3K reads the low address and goes on). size_t
 * and ptrdiff_t are 32 bits here, so the letter is left out. link.py wraps these names. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

int __real_vfprintf(FILE *file, const char *format, va_list arguments);
int __real_vsnprintf(char *out, size_t size, const char *format, va_list arguments);

/* `format` itself, or its copy in `room` without the letters; one too long for it is left as it is. */
static const char *plain(const char *format, char *room, size_t size) {
    size_t at = 0;
    if (strchr(format, 'z') == NULL && strchr(format, 't') == NULL) {
        return format;
    }
    if (strlen(format) >= size) {
        return format;
    }
    while (*format != 0) {
        if ((room[at++] = *format++) != '%') {
            continue;
        }
        while (*format != 0 && strchr("-+ #0123456789.*", *format) != NULL) {
            room[at++] = *format++;
        }
        if (*format == 'z' || *format == 't') {
            format++;
        }
        if (*format != 0) { /* the conversion, or %% */
            room[at++] = *format++;
        }
    }
    room[at] = 0;
    return room;
}

int __wrap_vfprintf(FILE *file, const char *format, va_list arguments) {
    char room[1024];
    return __real_vfprintf(file, plain(format, room, sizeof(room)), arguments);
}
int __wrap_vsnprintf(char *out, size_t size, const char *format, va_list arguments) {
    char room[1024];
    return __real_vsnprintf(out, size, plain(format, room, sizeof(room)), arguments);
}
int __wrap_fprintf(FILE *file, const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const int written = __wrap_vfprintf(file, format, arguments);
    va_end(arguments);
    return written;
}
int __wrap_snprintf(char *out, size_t size, const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const int written = __wrap_vsnprintf(out, size, format, arguments);
    va_end(arguments);
    return written;
}
