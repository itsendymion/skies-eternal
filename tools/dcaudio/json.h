/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Just enough JSON for manifest.json: objects, integers, booleans and strings, read and
 * written the way Python's json.dump(indent=1, sort_keys=True) writes them.
 */
#pragma once

#include <stdio.h>

typedef enum { J_NULL, J_BOOL, J_INT, J_STRING, J_OBJECT } JType;

typedef struct JValue JValue;

typedef struct {
    char *key;
    JValue *value;
} JPair;

struct JValue {
    JType type;
    long long number; /* J_BOOL: 0 or 1 */
    char *text;
    JPair *pairs;
    int count, capacity;
};

JValue *j_parse(const char *text); /* NULL when it isn't such JSON */
JValue *j_object(void);
JValue *j_int(long long value);
JValue *j_bool(int value);
JValue *j_string(const char *text);
JValue *j_get(const JValue *object, const char *key);
/* Sets a key, replacing (and freeing) its old value. */
void j_set(JValue *object, const char *key, JValue *value);
void j_write(FILE *out, const JValue *value);
void j_free(JValue *value);
