/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * manifest.json's JSON (json.h).
 */
#include "json.h"

#include <stdlib.h>
#include <string.h>

static JValue *make(JType type) {
    JValue *v = calloc(1, sizeof *v);
    v->type = type;
    return v;
}

JValue *j_object(void) { return make(J_OBJECT); }

JValue *j_int(long long value) {
    JValue *v = make(J_INT);
    v->number = value;
    return v;
}

JValue *j_bool(int value) {
    JValue *v = make(J_BOOL);
    v->number = value != 0;
    return v;
}

JValue *j_string(const char *text) {
    JValue *v = make(J_STRING);
    v->text = strdup(text);
    return v;
}

JValue *j_get(const JValue *object, const char *key) {
    if (object == NULL || object->type != J_OBJECT)
        return NULL;
    for (int i = 0; i < object->count; i++)
        if (strcmp(object->pairs[i].key, key) == 0)
            return object->pairs[i].value;
    return NULL;
}

void j_set(JValue *object, const char *key, JValue *value) {
    for (int i = 0; i < object->count; i++) {
        if (strcmp(object->pairs[i].key, key) == 0) {
            j_free(object->pairs[i].value);
            object->pairs[i].value = value;
            return;
        }
    }
    if (object->count == object->capacity) {
        object->capacity = object->capacity ? object->capacity * 2 : 8;
        object->pairs = realloc(object->pairs, sizeof(JPair) * object->capacity);
    }
    object->pairs[object->count].key = strdup(key);
    object->pairs[object->count].value = value;
    object->count++;
}

void j_free(JValue *value) {
    if (value == NULL)
        return;
    for (int i = 0; i < value->count; i++) {
        free(value->pairs[i].key);
        j_free(value->pairs[i].value);
    }
    free(value->pairs);
    free(value->text);
    free(value);
}

/* ---- Reading ---------------------------------------------------------------------------- */

static const char *space(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
        p++;
    return p;
}

static const char *string(const char *p, char **out) {
    size_t n = 0, size = 16;
    char *text = malloc(size);
    for (p++; *p != '\0' && *p != '"'; p++) {
        if (*p == '\\' && p[1] != '\0')
            p++;
        if (n + 1 >= size)
            text = realloc(text, size *= 2);
        text[n++] = *p;
    }
    text[n] = 0;
    if (*p != '"') {
        free(text);
        return NULL;
    }
    *out = text;
    return p + 1;
}

static const char *value(const char *p, JValue **out) {
    p = space(p);
    if (*p == '{') {
        JValue *object = j_object();
        p = space(p + 1);
        while (*p != '}') {
            char *key;
            JValue *item;
            if (*p != '"' || (p = string(p, &key)) == NULL) {
                j_free(object);
                return NULL;
            }
            p = space(p);
            if (*p != ':' || (p = value(p + 1, &item)) == NULL) {
                free(key);
                j_free(object);
                return NULL;
            }
            j_set(object, key, item);
            free(key);
            p = space(p);
            if (*p == ',')
                p = space(p + 1);
            else if (*p != '}') {
                j_free(object);
                return NULL;
            }
        }
        *out = object;
        return p + 1;
    }
    if (*p == '"') {
        JValue *v = make(J_STRING);
        if ((p = string(p, &v->text)) == NULL) {
            free(v);
            return NULL;
        }
        *out = v;
        return p;
    }
    if (strncmp(p, "true", 4) == 0 || strncmp(p, "false", 5) == 0) {
        *out = j_bool(*p == 't');
        return p + (*p == 't' ? 4 : 5);
    }
    if (strncmp(p, "null", 4) == 0) {
        *out = make(J_NULL);
        return p + 4;
    }
    if (*p == '-' || (*p >= '0' && *p <= '9')) {
        char *end;
        long long n = strtoll(p, &end, 10);
        if (*end == '.' || *end == 'e' || *end == 'E')
            return NULL;
        *out = j_int(n);
        return end;
    }
    return NULL;
}

JValue *j_parse(const char *text) {
    JValue *v = NULL;
    const char *end = value(text, &v);
    if (end == NULL || *space(end) != 0) {
        j_free(v);
        return NULL;
    }
    return v;
}

/* ---- Writing ---------------------------------------------------------------------------- */

static int by_key(const void *a, const void *b) {
    return strcmp(((const JPair *)a)->key, ((const JPair *)b)->key);
}

static void write_string(FILE *out, const char *text) {
    fputc('"', out);
    for (; *text; text++) {
        if (*text == '"' || *text == '\\')
            fputc('\\', out);
        fputc(*text, out);
    }
    fputc('"', out);
}

static void write_value(FILE *out, const JValue *v, int depth) {
    switch (v->type) {
    case J_NULL:
        fputs("null", out);
        break;
    case J_BOOL:
        fputs(v->number ? "true" : "false", out);
        break;
    case J_INT:
        fprintf(out, "%lld", v->number);
        break;
    case J_STRING:
        write_string(out, v->text);
        break;
    case J_OBJECT: {
        if (v->count == 0) {
            fputs("{}", out);
            break;
        }
        JPair *sorted = malloc(sizeof(JPair) * v->count);
        memcpy(sorted, v->pairs, sizeof(JPair) * v->count);
        qsort(sorted, v->count, sizeof(JPair), by_key);
        fputs("{\n", out);
        for (int i = 0; i < v->count; i++) {
            fprintf(out, "%*s", depth + 1, "");
            write_string(out, sorted[i].key);
            fputs(": ", out);
            write_value(out, sorted[i].value, depth + 1);
            fputs(i + 1 < v->count ? ",\n" : "\n", out);
        }
        fprintf(out, "%*s}", depth, "");
        free(sorted);
        break;
    }
    }
}

void j_write(FILE *out, const JValue *value) { write_value(out, value, 0); }
