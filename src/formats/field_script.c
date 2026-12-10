/*
 * Field scripts as Lua: buffers, constants, text tables, the decoder and the normal form
 * (field_script.h; decision 0024).
 *
 * The decoder reads a script the way src/formats/script_data.c (the port's byte-order
 * conversion) and tools/scripting/fieldscript.py do: it follows every entry's flow,
 * stepping over each instruction by its handler's operand layout, and follows jumps,
 * calls, switch tables, message offsets and register_payload's instruction. Code no flow
 * reaches is not decoded, as the interpreter never runs it.
 */

#include "field_script.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HEADER_SIZE 0xCu
#define ENTRY_SIZE 0x14u
#define MARKER 0xDu
#define END_TOKEN 0x1Du
#define OPCODE_GOTO 0xAu

const uint32_t fs_default_frame[2] = {0x04000000u, 0x3F800000u};

static void *grow(void *items, size_t *capacity, size_t needed, size_t size) {
    if (needed <= *capacity) {
        return items;
    }
    size_t next = *capacity ? *capacity * 2 : 16;
    while (next < needed) {
        next *= 2;
    }
    void *moved = realloc(items, next * size);
    if (moved == NULL) {
        fprintf(stderr, "field scripts: out of memory\n");
        abort();
    }
    *capacity = next;
    return moved;
}

static char *copy_string(const char *text) {
    size_t n = strlen(text) + 1;
    char *copy = malloc(n);
    if (copy == NULL) {
        abort();
    }
    memcpy(copy, text, n);
    return copy;
}

/* --------------------------------------------------------------------------- */
/* Buffers */

void fs_buffer_free(FsBuffer *b) {
    free(b->data);
    memset(b, 0, sizeof(*b));
}

void fs_buffer_add(FsBuffer *b, const void *data, size_t length) {
    b->data = grow(b->data, &b->capacity, b->length + length + 1, 1);
    memcpy(b->data + b->length, data, length);
    b->length += length;
    b->data[b->length] = 0;
}

void fs_buffer_printf(FsBuffer *b, const char *format, ...) {
    va_list args;
    va_start(args, format);
    va_list again;
    va_copy(again, args);
    int n = vsnprintf(NULL, 0, format, args);
    va_end(args);
    if (n > 0) {
        b->data = grow(b->data, &b->capacity, b->length + (size_t)n + 1, 1);
        vsnprintf(b->data + b->length, (size_t)n + 1, format, again);
        b->length += (size_t)n;
    }
    va_end(again);
}

/* --------------------------------------------------------------------------- */
/* String constants */

void fs_strings_free(FsStrings *s) {
    for (size_t i = 0; i < s->count; i++) {
        free(s->ident[i]);
        free(s->value[i]);
    }
    free(s->ident);
    free(s->value);
    memset(s, 0, sizeof(*s));
}

const char *fs_strings_value(const FsStrings *s, const char *ident) {
    for (size_t i = 0; i < s->count; i++) {
        if (strcmp(s->ident[i], ident) == 0) {
            return s->value[i];
        }
    }
    return NULL;
}

const char *fs_strings_ident(const FsStrings *s, const char *value) {
    for (size_t i = 0; i < s->count; i++) {
        if (strcmp(s->value[i], value) == 0) {
            return s->ident[i];
        }
    }
    return NULL;
}

int fs_strings_add(FsStrings *s, const char *ident, const char *value) {
    if (fs_strings_value(s, ident) != NULL) {
        return 0;
    }
    size_t capacity = s->capacity;
    s->ident = grow(s->ident, &capacity, s->count + 1, sizeof(char *));
    capacity = s->capacity;
    s->value = grow(s->value, &capacity, s->count + 1, sizeof(char *));
    s->capacity = capacity;
    s->ident[s->count] = copy_string(ident);
    s->value[s->count] = copy_string(value);
    s->count++;
    return 1;
}

const char *fs_strings_intern(FsStrings *s, const char *value) {
    const char *known = fs_strings_ident(s, value);
    if (known != NULL) {
        return known;
    }
    size_t n = strlen(value);
    if (n == 0 || n > 64) {
        return NULL;
    }
    char base[80];
    size_t k = 0;
    if (value[0] >= '0' && value[0] <= '9') {
        base[k++] = '_';
    }
    for (size_t i = 0; i < n; i++) {
        char c = value[i];
        int letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        if (!letter && c != '.') {
            return NULL;
        }
        base[k++] = letter ? c : '_';
    }
    base[k] = 0;
    char ident[96];
    snprintf(ident, sizeof(ident), "%s", base);
    for (int suffix = 2; fs_strings_value(s, ident) != NULL; suffix++) {
        snprintf(ident, sizeof(ident), "%s_%d", base, suffix);
    }
    fs_strings_add(s, ident, value);
    return s->ident[s->count - 1];
}

/* --------------------------------------------------------------------------- */
/* Text tables */

void fs_messages_free(FsMessages *m) {
    for (size_t i = 0; i < m->count; i++) {
        free(m->items[i].key);
        free(m->items[i].name);
        free(m->items[i].text);
        free(m->items[i].frame);
    }
    free(m->items);
    memset(m, 0, sizeof(*m));
}

FsMessage *fs_messages_add(FsMessages *m, const char *key, const char *name, const uint8_t *text, size_t length,
                           const uint32_t *frame, size_t frame_words) {
    m->items = grow(m->items, &m->capacity, m->count + 1, sizeof(FsMessage));
    FsMessage *item = &m->items[m->count++];
    memset(item, 0, sizeof(*item));
    item->key = copy_string(key);
    item->name = name != NULL ? copy_string(name) : NULL;
    item->text = malloc(length + 1);
    if (item->text == NULL) {
        abort();
    }
    memcpy(item->text, text, length);
    item->text[length] = 0;
    item->length = length;
    if (frame_words != 0) {
        item->frame = malloc(frame_words * sizeof(uint32_t));
        if (item->frame == NULL) {
            abort();
        }
        memcpy(item->frame, frame, frame_words * sizeof(uint32_t));
    }
    item->frame_words = frame_words;
    return item;
}

FsMessage *fs_messages_find(const FsMessages *m, const char *key) {
    for (size_t i = 0; i < m->count; i++) {
        if (strcmp(m->items[i].key, key) == 0) {
            return &m->items[i];
        }
    }
    return NULL;
}

size_t fs_speaker_split(const uint8_t *text, size_t length, char *speaker, size_t size) {
    static const uint8_t open[] = {'\\', 'h', '(', 0x81, 0x73};
    if (length < sizeof(open) + 3 || memcmp(text, open, sizeof(open)) != 0) {
        return 0;
    }
    size_t i = sizeof(open), k = 0;
    while (i + 2 < length && !(text[i] == 0x81 && text[i + 1] == 0x74 && text[i + 2] == ')')) {
        uint8_t ch = text[i];
        if (ch <= 0x20 || ch > 0x7F || ch == '"' || ch == '\\' || k + 1 >= size) {
            return 0; /* not a plain name (a real space would not come back as 0x7F) */
        }
        speaker[k++] = ch == 0x7F ? ' ' : (char)ch;
        i++;
    }
    if (k == 0 || i + 2 >= length) {
        return 0;
    }
    speaker[k] = 0;
    return i + 3;
}

void fs_speaker_join(const char *speaker, const uint8_t *rest, size_t length, FsBuffer *out) {
    static const uint8_t open[] = {'\\', 'h', '(', 0x81, 0x73};
    static const uint8_t close[] = {0x81, 0x74, ')'};
    fs_buffer_add(out, open, sizeof(open));
    for (const char *p = speaker; *p != 0; p++) {
        uint8_t ch = *p == ' ' ? 0x7F : (uint8_t)*p;
        fs_buffer_add(out, &ch, 1);
    }
    fs_buffer_add(out, close, sizeof(close));
    fs_buffer_add(out, rest, length);
}

/* --------------------------------------------------------------------------- */
/* The decoder */

typedef struct Decoder {
    FsScript *s;
    int32_t *index_at; /* per word: the instruction decoded there, plus one */
    uint32_t *pending;
    size_t pending_count;
    size_t pending_capacity;
    FsIns *inner; /* register_payload instructions, kept apart until the end */
    size_t inner_count;
    size_t inner_capacity;
} Decoder;

static uint32_t swap32(uint32_t v) {
    return v >> 24 | (v >> 8 & 0xFF00u) | (v << 8 & 0xFF0000u) | v << 24;
}

uint32_t fs_word(const FsScript *s, uint32_t at) {
    const uint8_t *p = s->data + at;
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static int fits(const FsScript *s, uint32_t at) {
    return at % 4 == 0 && s->length >= 4 && at <= s->length - 4;
}

static void problem(Decoder *d, const char *what, uint32_t at, uint32_t value) {
    FsScript *s = d->s;
    if (s->problems++ == 0) {
        snprintf(s->problem, sizeof(s->problem), "%s at body+0x%X (0x%X)", what, at - s->body, value);
    }
}

static void push_pending(Decoder *d, uint32_t at) {
    d->pending = grow(d->pending, &d->pending_capacity, d->pending_count + 1, sizeof(uint32_t));
    d->pending[d->pending_count++] = at;
}

static int is_sentinel(uint32_t word) {
    return word == 0x7F7FFFFFu || word == 0x00800000u || word == 0x7FFFFFFFu || word == 0x7FFFFFFEu;
}

static FsOperand *add_operand(Decoder *d, char kind, uint32_t at) {
    FsScript *s = d->s;
    s->operands = grow(s->operands, &s->operand_capacity, s->operand_count + 1, sizeof(FsOperand));
    FsOperand *op = &s->operands[s->operand_count++];
    memset(op, 0, sizeof(*op));
    op->kind = kind;
    op->at = at;
    return op;
}

/* An expression at `at`: its operand, and the offset after it (0 on a problem). */
static uint32_t expression(Decoder *d, uint32_t at) {
    FsScript *s = d->s;
    if (!fits(s, at)) {
        problem(d, "expression past the end of the file", at, 0);
        return 0;
    }
    FsOperand *op = add_operand(d, 'X', at);
    if (is_sentinel(fs_word(s, at))) {
        op->sentinel = 1;
        op->words = 1;
        return at + 4;
    }
    uint32_t start = at;
    for (;;) {
        if (!fits(s, at)) {
            problem(d, "expression without its 0x1D token", start, 0);
            return 0;
        }
        uint32_t token = fs_word(s, at);
        if (token == END_TOKEN) {
            s->operands[s->operand_count - 1].words = (at - start) / 4;
            return at + 4;
        }
        if (token >= 0x04000000u && token < 0x08000000u) {
            at += 4;
            if (!fits(s, at)) {
                problem(d, "expression past the end of the file", start, token);
                return 0;
            }
        }
        at += 4;
    }
}

static int string_ends(const FsScript *s, uint32_t at) {
    return at < s->length && memchr(s->data + at, 0, s->length - at) != NULL;
}

static uint32_t operands(Decoder *d, const FsIns *ins, uint32_t at, const char **layout);

static uint32_t repeat(Decoder *d, const FsIns *ins, uint32_t at, const char **layout, uint32_t count) {
    FsScript *s = d->s;
    if (count > (s->length - at) / 4) {
        problem(d, "count larger than the file", at - 4, count);
        return 0;
    }
    const char *group = *layout;
    const char *rest = strchr(group, ')');
    for (uint32_t n = 0; n < count; n++) {
        const char *cursor = group;
        at = operands(d, ins, at, &cursor);
        if (at == 0) {
            return 0;
        }
    }
    *layout = rest;
    return at;
}

/* Steps over a layout up to its end or a ')'; returns the offset after (0 on a problem). */
static uint32_t operands(Decoder *d, const FsIns *ins, uint32_t at, const char **layout) {
    FsScript *s = d->s;
    uint32_t count = 0;
    const char *p = *layout;
    while (*p != 0 && *p != ')') {
        char kind = *p;
        if (kind == 'X') {
            at = expression(d, at);
            if (at == 0) {
                return 0;
            }
        } else if (strchr("WJSTRNC", kind) != NULL) {
            if (!fits(s, at)) {
                problem(d, "operand past the end of the file", at, ins->opcode);
                return 0;
            }
            uint32_t raw = fs_word(s, at);
            FsOperand *op = add_operand(d, kind, at);
            op->raw = raw;
            if (kind == 'J') {
                uint32_t value = raw;
                if (ins->opcode == OPCODE_GOTO && raw > 0x10000u && raw < 0xFFFF0000u) {
                    value = swap32(raw); /* script_cmd_goto's in-place swap */
                }
                op->value = at + (value & ~3u);
                if (op->value < s->body || !fits(s, op->value)) {
                    problem(d, "jump outside the script body", at, raw);
                } else {
                    op->valid = 1;
                    push_pending(d, op->value);
                }
            } else if (kind == 'S' || kind == 'T') {
                op->value = at + raw;
                op->valid = string_ends(s, op->value);
                if (!op->valid) {
                    problem(d, "string offset outside the file", at, raw);
                }
            } else if (kind == 'R') {
                op->value = at + (raw & ~3u);
                if (!fits(s, op->value) || fs_word(s, op->value) != 9) {
                    problem(d, "message offset that is not an opcode-9 frame", at, raw);
                } else {
                    op->valid = 1;
                    push_pending(d, op->value);
                }
            } else {
                op->value = raw;
                count = raw;
            }
            at += 4;
            if (kind == 'N') {
                p += 2; /* past the '(' */
                at = repeat(d, ins, at, &p, count);
                if (at == 0) {
                    return 0;
                }
            }
        } else if (kind == 'P') {
            p += 2;
            at = repeat(d, ins, at, &p, count);
            if (at == 0) {
                return 0;
            }
        }
        p++;
    }
    *layout = p;
    return at;
}

static int opcode_word(const FsScript *s, uint32_t at) {
    if (!fits(s, at)) {
        return 0;
    }
    uint32_t value = fs_word(s, at);
    if (value == MARKER) {
        return 1;
    }
    if (value > 0x10000u) {
        value = swap32(value);
    }
    return value < FS_OPCODES;
}

/* Decodes the instruction at `at` into `ins`; 0 on a problem. */
static int instruction(Decoder *d, uint32_t at, FsIns *ins) {
    FsScript *s = d->s;
    memset(ins, 0, sizeof(*ins));
    ins->at = at;
    uint32_t opcode = fs_word(s, at);
    if (opcode == MARKER) {
        ins->marker = 1;
        at += 4;
        if (!fits(s, at)) {
            problem(d, "marker at the end of the file", ins->at, opcode);
            return 0;
        }
        opcode = fs_word(s, at);
    }
    if (opcode > 0x10000u) {
        opcode = swap32(opcode);
        ins->swapped = 1;
    }
    if (opcode >= FS_OPCODES) {
        problem(d, "not an opcode", at, opcode);
        return 0;
    }
    const char *layout = s->table->op[opcode].layout;
    if (layout == NULL || s->table->op[opcode].name == NULL) {
        problem(d, "opcode whose handler the table does not know", at, opcode);
        return 0;
    }
    ins->opat = at;
    ins->opcode = (uint16_t)opcode;
    ins->first = (uint32_t)s->operand_count;
    uint32_t start = at + 4;
    if (layout[0] == '!') {
        ins->end = at + 4; /* the handler never moves the cursor on */
        return 1;
    }
    if (layout[0] == '@') {
        start = at;
        layout++;
    }
    if (strcmp(layout, "#9") == 0) {
        uint32_t end = start;
        while (fits(s, end) && fs_word(s, end) != END_TOKEN) {
            end += 4;
        }
        if (!fits(s, end)) {
            problem(d, "opcode 9 without its 0x1D word", ins->at, 0);
            return 0;
        }
        FsOperand *op = add_operand(d, 'F', start);
        op->words = (end - start) / 4;
        end += 4;
        ins->end = end;
        ins->count = 1;
        ins->falls = (uint8_t)opcode_word(s, end);
        if (!ins->falls) {
            ins->message = 1;
            ins->text = end;
            if (!string_ends(s, end)) {
                problem(d, "message without its NUL", end, 0);
            }
        }
        return 1;
    }
    if (strcmp(layout, "#A") == 0) {
        uint32_t end = expression(d, start);
        if (end == 0 || !fits(s, end)) {
            problem(d, "broadcast count past the end of the file", ins->at, opcode);
            return 0;
        }
        uint32_t count = fs_word(s, end);
        FsOperand *op = add_operand(d, 'L', end);
        op->value = count;
        end += 4;
        if (count == 0x10000u) {
            ins->end = end; /* the broadcast path leaves the cursor at the opcode */
            ins->count = (uint32_t)s->operand_count - ins->first;
            return 1;
        }
        if (count > (s->length - end) / 4) {
            problem(d, "count larger than the file", end - 4, count);
            return 0;
        }
        for (uint32_t n = 0; n < count; n++) {
            end = expression(d, end);
            if (end == 0) {
                return 0;
            }
        }
        ins->end = end;
        ins->falls = 1;
        ins->count = (uint32_t)s->operand_count - ins->first;
        return 1;
    }
    if (strcmp(layout, "#B") == 0) {
        uint32_t end = expression(d, start);
        if (end == 0 || !fits(s, end)) {
            problem(d, "payload size past the end of the file", ins->at, opcode);
            return 0;
        }
        uint32_t size = fs_word(s, end);
        FsOperand *op = add_operand(d, 'W', end);
        op->value = size;
        ins->count = (uint32_t)s->operand_count - ins->first;
        if (size > s->length - end - 4) {
            problem(d, "payload larger than the file", end, size);
            return 0;
        }
        uint32_t payload = end + 4;
        uint32_t after = end + (((size >> 2) + 1) << 2);
        if (size >= 4) {
            FsIns inner;
            if (!instruction(d, payload, &inner)) {
                return 0;
            }
            if (inner.end > after) {
                problem(d, "payload instruction longer than its payload", payload, size);
                return 0;
            }
            inner.inner = 1;
            d->inner = grow(d->inner, &d->inner_capacity, d->inner_count + 1, sizeof(FsIns));
            d->inner[d->inner_count++] = inner;
            ins->payload = payload;
        }
        ins->end = after;
        ins->falls = 1;
        return 1;
    }
    const char *cursor = layout;
    uint32_t end = operands(d, ins, start, &cursor);
    if (end == 0) {
        return 0;
    }
    ins->count = (uint32_t)s->operand_count - ins->first;
    ins->end = end;
    ins->falls = s->table->op[opcode].special != FS_SPECIAL_GOTO && s->table->op[opcode].special != FS_SPECIAL_RETURN;
    return 1;
}

static int by_address(const void *a, const void *b) {
    const FsIns *x = a, *y = b;
    if (x->at != y->at) {
        return x->at < y->at ? -1 : 1;
    }
    return (int)x->inner - (int)y->inner;
}

int fs_decode(FsScript *s, const FsTable *table, const uint8_t *data, uint32_t length) {
    memset(s, 0, sizeof(*s));
    s->table = table;
    s->data = malloc(length + 4);
    if (s->data == NULL) {
        abort();
    }
    memcpy(s->data, data, length);
    memset(s->data + length, 0, 4);
    s->length = length;
    if (length < HEADER_SIZE) {
        snprintf(s->problem, sizeof(s->problem), "%u bytes, shorter than the header", length);
        return 0;
    }
    for (int i = 0; i < 4; i++) {
        s->date[i] = (uint16_t)(data[2 * i] << 8 | data[2 * i + 1]);
    }
    uint32_t count = fs_word(s, 8);
    if (count > (length - HEADER_SIZE) / ENTRY_SIZE) {
        snprintf(s->problem, sizeof(s->problem), "an entry table of %u entries is larger than the file", count);
        return 0;
    }
    s->body = HEADER_SIZE + count * ENTRY_SIZE;
    s->entries = calloc(count ? count : 1, sizeof(FsEntry));
    s->entry_count = count;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t at = HEADER_SIZE + i * ENTRY_SIZE;
        uint32_t raw = fs_word(s, at);
        memcpy(s->entries[i].name, data + at + 4, 16);
        s->entries[i].name[16] = 0;
        s->entries[i].offset = s->body + (raw & ~3u);
        s->entries[i].flags = raw & 3u;
    }

    Decoder d;
    memset(&d, 0, sizeof(d));
    d.s = s;
    d.index_at = calloc(length / 4 + 1, sizeof(int32_t));
    for (uint32_t i = 0; i < count; i++) {
        uint32_t at = s->entries[i].offset;
        if (at >= length || !fits(s, at)) {
            problem(&d, "entry outside the script body", at, i);
            continue;
        }
        push_pending(&d, at);
        while (d.pending_count != 0) {
            uint32_t offset = d.pending[--d.pending_count];
            while (fits(s, offset) && d.index_at[offset / 4] == 0) {
                FsIns ins;
                if (!instruction(&d, offset, &ins)) {
                    break;
                }
                s->ins = grow(s->ins, &s->ins_capacity, s->ins_count + 1, sizeof(FsIns));
                s->ins[s->ins_count++] = ins;
                d.index_at[offset / 4] = (int32_t)s->ins_count;
                if (!ins.falls) {
                    break;
                }
                offset = ins.end;
            }
            if (!fits(s, offset) && !(offset < length && d.index_at[offset / 4] != 0)) {
                problem(&d, "flow runs off the end of the file", offset, 0);
            }
        }
    }
    for (size_t i = 0; i < d.inner_count; i++) {
        s->ins = grow(s->ins, &s->ins_capacity, s->ins_count + 1, sizeof(FsIns));
        s->ins[s->ins_count++] = d.inner[i];
    }
    qsort(s->ins, s->ins_count, sizeof(FsIns), by_address);
    free(d.inner);
    free(d.pending);
    free(d.index_at);
    return 1;
}

void fs_free(FsScript *s) {
    free(s->data);
    free(s->entries);
    free(s->ins);
    free(s->operands);
    memset(s, 0, sizeof(*s));
}

static const FsIns *find(const FsScript *s, uint32_t at, int inner) {
    size_t lo = 0, hi = s->ins_count;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (s->ins[mid].at < at || (s->ins[mid].at == at && s->ins[mid].inner < inner)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo < s->ins_count && s->ins[lo].at == at && s->ins[lo].inner == inner) {
        return &s->ins[lo];
    }
    return NULL;
}

const FsIns *fs_ins_at(const FsScript *s, uint32_t at) {
    return find(s, at, 0);
}

/* --------------------------------------------------------------------------- */
/* The normal form */

static void escaped(FsBuffer *out, const uint8_t *bytes, size_t length) {
    fs_buffer_add(out, "\"", 1);
    for (size_t i = 0; i < length; i++) {
        uint8_t c = bytes[i];
        if (c >= 0x20 && c < 0x7F && c != '"' && c != '\\') {
            fs_buffer_add(out, &c, 1);
        } else {
            fs_buffer_printf(out, "\\x%02X", c);
        }
    }
    fs_buffer_add(out, "\"", 1);
}

static void message_content(const FsScript *s, const FsIns *frame, FsBuffer *out) {
    const FsOperand *words = &s->operands[frame->first];
    fs_buffer_add(out, "msg[", 4);
    for (uint32_t i = 0; i < words->words; i++) {
        fs_buffer_printf(out, i ? " %08X" : "%08X", fs_word(s, words->at + 4 * i));
    }
    fs_buffer_add(out, "]", 1);
    const uint8_t *text = s->data + frame->text;
    const uint8_t *end = memchr(text, 0, s->length - frame->text);
    escaped(out, text, end != NULL ? (size_t)(end - text) : s->length - frame->text);
}

/* The number of code instruction `at` (counting only code, in address order), or -1. */
static long code_number(const FsScript *s, const long *numbers, uint32_t at) {
    const FsIns *ins = fs_ins_at(s, at);
    if (ins == NULL || ins->message) {
        return -1;
    }
    return numbers[ins - s->ins];
}

static void target(const FsScript *s, const long *numbers, uint32_t at, FsBuffer *out) {
    long n = code_number(s, numbers, at);
    const FsIns *ins = fs_ins_at(s, at);
    if (n >= 0) {
        fs_buffer_printf(out, "@%ld", n);
    } else if (ins != NULL && ins->message) {
        message_content(s, ins, out);
    } else {
        fs_buffer_printf(out, "@?%X", at - s->body);
    }
}

static void instruction_line(const FsScript *s, const long *numbers, const FsIns *ins, FsBuffer *out) {
    fs_buffer_printf(out, "%s%02X", ins->marker ? "+" : "", ins->opcode);
    for (uint32_t i = 0; i < ins->count; i++) {
        const FsOperand *op = &s->operands[ins->first + i];
        fs_buffer_add(out, " ", 1);
        switch (op->kind) {
        case 'X':
            fs_buffer_add(out, op->sentinel ? "s(" : "x(", 2);
            for (uint32_t w = 0; w < op->words; w++) {
                fs_buffer_printf(out, w ? " %X" : "%X", fs_word(s, op->at + 4 * w));
            }
            fs_buffer_add(out, ")", 1);
            break;
        case 'J':
            if (op->valid) {
                target(s, numbers, op->value, out);
            } else {
                fs_buffer_printf(out, "j%08X", op->raw);
            }
            break;
        case 'R':
            if (op->valid) {
                target(s, numbers, op->value, out);
            } else {
                fs_buffer_printf(out, "r%08X", op->raw);
            }
            break;
        case 'S':
        case 'T':
            if (op->valid) {
                escaped(out, s->data + op->value, strlen((const char *)s->data + op->value));
            } else {
                fs_buffer_printf(out, "s%08X", op->raw);
            }
            break;
        default:
            if (op->kind == 'F') { /* an opcode-9 frame */
                fs_buffer_add(out, "frame(", 6);
                for (uint32_t w = 0; w < op->words; w++) {
                    fs_buffer_printf(out, w ? " %X" : "%X", fs_word(s, op->at + 4 * w));
                }
                fs_buffer_add(out, ")", 1);
            } else if (op->kind == 'W' && s->table->op[ins->opcode].special == FS_SPECIAL_LATER) {
                fs_buffer_add(out, "size", 4); /* the payload's padding never runs */
            } else {
                fs_buffer_printf(out, "%c%X", op->kind, op->value);
            }
            break;
        }
    }
    if (ins->payload != 0) {
        const FsIns *inner = find(s, ins->payload, 1);
        fs_buffer_add(out, " {", 2);
        if (inner != NULL) {
            instruction_line(s, numbers, inner, out);
        }
        fs_buffer_add(out, "}", 1);
    }
}

typedef struct EntryOrder {
    const FsEntry *entry;
    uint32_t index;
} EntryOrder;

static int by_name(const void *a, const void *b) {
    const EntryOrder *x = a, *y = b;
    int c = strcmp(x->entry->name, y->entry->name);
    if (c != 0) {
        return c;
    }
    return x->index < y->index ? -1 : x->index > y->index;
}

void fs_normal_form(const FsScript *s, FsBuffer *out) {
    long *numbers = calloc(s->ins_count + 1, sizeof(long));
    long n = 0;
    for (size_t i = 0; i < s->ins_count; i++) {
        numbers[i] = s->ins[i].inner || s->ins[i].message ? -1 : n++;
    }
    EntryOrder *order = calloc(s->entry_count + 1, sizeof(EntryOrder));
    for (uint32_t i = 0; i < s->entry_count; i++) {
        order[i].entry = &s->entries[i];
        order[i].index = i;
    }
    qsort(order, s->entry_count, sizeof(EntryOrder), by_name);
    for (uint32_t i = 0; i < s->entry_count; i++) {
        fs_buffer_printf(out, "entry %s/%u ", order[i].entry->name, order[i].entry->flags);
        target(s, numbers, order[i].entry->offset, out);
        fs_buffer_add(out, "\n", 1);
    }
    for (size_t i = 0; i < s->ins_count; i++) {
        const FsIns *ins = &s->ins[i];
        if (numbers[i] < 0) {
            continue;
        }
        fs_buffer_printf(out, "%ld: ", numbers[i]);
        instruction_line(s, numbers, ins, out);
        if (ins->falls) {
            const FsIns *next = fs_ins_at(s, ins->end);
            if (next != NULL && next->message) {
                fs_buffer_add(out, " > ", 3);
                message_content(s, next, out);
            } else if (next == NULL) {
                fs_buffer_add(out, " > ?", 4);
            }
        }
        fs_buffer_add(out, "\n", 1);
    }
    free(order);
    free(numbers);
}

int fs_compare(const FsScript *a, const FsScript *b, char *difference, size_t size) {
    FsBuffer x = {0}, y = {0};
    fs_normal_form(a, &x);
    fs_normal_form(b, &y);
    int same = x.length == y.length && (x.length == 0 || memcmp(x.data, y.data, x.length) == 0);
    if (!same && difference != NULL && size != 0) {
        const char *p = x.data ? x.data : "", *q = y.data ? y.data : "";
        const char *line_p = p, *line_q = q;
        while (*p != 0 && *p == *q) {
            if (*p == '\n') {
                line_p = p + 1;
                line_q = q + 1;
            }
            p++;
            q++;
        }
        const char *end_p = strchr(line_p, '\n'), *end_q = strchr(line_q, '\n');
        int len_p = (int)(end_p ? end_p - line_p : (long)strlen(line_p));
        int len_q = (int)(end_q ? end_q - line_q : (long)strlen(line_q));
        snprintf(difference, size, "disc: %.*s | lua: %.*s", len_p > 300 ? 300 : len_p, line_p,
                 len_q > 300 ? 300 : len_q, line_q);
    }
    fs_buffer_free(&x);
    fs_buffer_free(&y);
    return same;
}
