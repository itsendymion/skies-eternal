/*
 * The field-script decompiler: a decoded script (field_script.h) to Lua in the subset
 * field_compile.c compiles back, and a text table (decision 0024).
 *
 * The code becomes functions: one per entry (named as the entry), and a `local function`
 * where a jump or call lands in the middle of another function's code. Control flow
 * becomes `if`/`else`/`while` where the jumps have the shapes the original compiler
 * emitted for them, and stays `if not (E) then goto L end` and `goto L` elsewhere, so every
 * script converts and compiles back to the same normal form (fs_normal_form).
 */

#include "field_script.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Decompiler {
    const FsScript *s;
    FsStrings *strings;
    FsDecompiled *out;
    char *error;
    size_t error_size;
    int failed;
    const char *script;
    /* code items: the instructions that are code, in address order */
    const FsIns **code;
    long count;
    long *code_of;       /* per instruction of s->ins: its code number, or -1 */
    long *region_of;     /* per code item */
    char **region_name;  /* per code item that starts a region */
    int *region_entry;   /* per code item: 1 when an entry starts there */
    long *incoming_first; /* per code item + 1: CSR of the jumps that land on it */
    long *incoming;
    char *needs_label;
    int labels_known;    /* the second pass: needs_label is complete */
    int join_at_end;     /* a structured construct joins at the region's end */
    long region_end;
    char **message_key;  /* per instruction of s->ins that is a message frame */
    int inline_count;
    int depth;           /* the statement being written: its indentation */
    FsBuffer *lua;
} Decompiler;

static void fail(Decompiler *d, const char *format, const char *detail, uint32_t at) {
    if (d->failed) {
        return;
    }
    d->failed = 1;
    char what[200];
    snprintf(what, sizeof(what), format, detail);
    snprintf(d->error, d->error_size, "%s at body+0x%X", what, at >= d->s->body ? at - d->s->body : at);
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

static long code_at(const Decompiler *d, uint32_t at) {
    const FsIns *ins = fs_ins_at(d->s, at);
    return ins != NULL ? d->code_of[ins - d->s->ins] : -1;
}

static const FsOperand *operand(const Decompiler *d, const FsIns *ins, uint32_t i) {
    return &d->s->operands[ins->first + i];
}

static int special_of(const Decompiler *d, const FsIns *ins) {
    return d->s->table->op[ins->opcode].special;
}

/* --------------------------------------------------------------------------- */
/* Names */

static const char *const language_words[] = {
    "and", "break", "do", "else", "elseif", "end", "false", "for", "function", "goto", "if", "in", "local",
    "nil", "not", "or", "repeat", "return", "then", "true", "until", "while", "go", "call", "jump",
    "jump_word", "fall_into", "available", "later", "switch", "default", "all", "text", "var", "byte", "tbl",
    "flags", "flag", "party", "obj", "files", "none", "ground", "unset", "unset2", "rpn", "imm", "num",
    "float_bits", "assign", "op_and", "op_or", "op_mul", "op_div", "op_mod", "op_add", "op_sub", "date",
    "entry_names", "require", "set_var", "set_byte", "set_table", NULL};

static int identifier(const char *name) {
    if (!((name[0] >= 'a' && name[0] <= 'z') || (name[0] >= 'A' && name[0] <= 'Z') || name[0] == '_')) {
        return 0;
    }
    for (const char *p = name; *p != 0; p++) {
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_')) {
            return 0;
        }
    }
    return 1;
}

static int label_shaped(const char *name) {
    if (name[0] != 'L' || strlen(name) < 6) {
        return 0;
    }
    for (const char *p = name + 1; *p != 0; p++) {
        if (!((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'F'))) {
            return 0;
        }
    }
    return 1;
}

static int reserved(const Decompiler *d, const char *name) {
    for (int i = 0; language_words[i] != NULL; i++) {
        if (strcmp(language_words[i], name) == 0) {
            return 1;
        }
    }
    for (int op = 0; op < FS_OPCODES; op++) {
        if (d->s->table->op[op].name != NULL && strcmp(d->s->table->op[op].name, name) == 0) {
            return 1;
        }
    }
    return label_shaped(name);
}

/* A Lua name for `name` that is not `taken`: the name itself when it can be, else one
 * made from it. */
static char *lua_name(const Decompiler *d, const char *name, char **taken, size_t taken_count, int check_reserved) {
    char base[40];
    size_t k = 0;
    if (!((name[0] >= 'a' && name[0] <= 'z') || (name[0] >= 'A' && name[0] <= 'Z') || name[0] == '_')) {
        base[k++] = '_';
    }
    for (const char *p = name; *p != 0 && k < 30; p++) {
        int ok = (*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_';
        base[k++] = ok ? *p : '_';
    }
    base[k] = 0;
    char candidate[48];
    snprintf(candidate, sizeof(candidate), "%s", base);
    for (int n = 2;; n++) {
        int clash = check_reserved && reserved(d, candidate);
        if (!check_reserved) {
            for (int i = 0; language_words[i] != NULL && i < 22; i++) {
                if (strcmp(language_words[i], candidate) == 0) {
                    clash = 1;
                }
            }
        }
        for (size_t i = 0; i < taken_count && !clash; i++) {
            if (taken[i] != NULL && strcmp(taken[i], candidate) == 0) {
                clash = 1;
            }
        }
        if (!clash) {
            return copy_string(candidate);
        }
        snprintf(candidate, sizeof(candidate), "%s_%d", base, n);
    }
}

/* --------------------------------------------------------------------------- */
/* Expressions */

enum { E_NUM, E_IMM, E_VAR, E_TBL, E_FLAG, E_BYTE, E_OP, E_GHOST };

typedef struct ENode {
    int kind;
    uint32_t token;
    uint32_t value;
    int left, right;
} ENode;

typedef struct Tree {
    ENode nodes[600];
    int count;
    int root;
} Tree;

static int add_enode(Tree *t, int kind, uint32_t token, uint32_t value, int left, int right) {
    if (t->count == (int)(sizeof(t->nodes) / sizeof(t->nodes[0]))) {
        return -1;
    }
    ENode *n = &t->nodes[t->count];
    n->kind = kind;
    n->token = token;
    n->value = value;
    n->left = left;
    n->right = right;
    return t->count++;
}

/* Builds the tree of an expression's words (no 0x1D); 0 when the words are not one value
 * (or one assignment, whose copy stays above it) that Lua can spell. */
static int build_tree(const uint32_t *w, uint32_t n, Tree *t) {
    int stack[64];
    int depth = 0;
    t->count = 0;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t token = w[i];
        int node;
        if (token <= 22) {
            if (depth < 2) {
                return 0;
            }
            int b = stack[--depth], a = stack[--depth];
            if (t->nodes[a].kind == E_GHOST || t->nodes[b].kind == E_GHOST) {
                return 0;
            }
            node = add_enode(t, E_OP, token, 0, a, b);
            if (node < 0) {
                return 0;
            }
            stack[depth++] = node;
            if (token == 10) {
                if (i != n - 1) {
                    return 0; /* the copy it leaves would take part in what follows */
                }
                stack[depth++] = add_enode(t, E_GHOST, 0, 0, -1, -1);
            }
            continue;
        }
        uint32_t top = token >> 24;
        if (top == 0x50) {
            node = add_enode(t, E_VAR, token, token & 0xFFFFFF, -1, -1);
        } else if (top == 0x40) {
            node = add_enode(t, E_TBL, token, token & 0xFFFFFF, -1, -1);
        } else if (top == 0x20) {
            node = add_enode(t, E_FLAG, token, token & 0xFFFFFF, -1, -1);
        } else if (top == 0x10) {
            node = add_enode(t, E_BYTE, token, token & 0xFFFFFF, -1, -1);
        } else if (top == 0x08) {
            node = add_enode(t, E_IMM, token, token & 0xFFFFFF, -1, -1);
        } else if (token == 0x04000000u && i + 1 < n) {
            node = add_enode(t, E_NUM, token, w[++i], -1, -1);
        } else {
            return 0; /* a token that pushes nothing, or another top byte the game also reads */
        }
        if (node < 0 || depth == 64) {
            return 0;
        }
        stack[depth++] = node;
    }
    if (depth == 1) {
        t->root = stack[0];
        return 1;
    }
    if (depth == 2 && t->nodes[stack[1]].kind == E_GHOST) {
        t->root = stack[0];
        return 1;
    }
    return 0;
}

/* Lua's precedence of a node as written (leaves and calls bind tightest). */
static int precedence(const ENode *n) {
    if (n->kind != E_OP) {
        return 100;
    }
    switch (n->token) {
    case 9: return 1;
    case 8: return 2;
    case 0: case 1: case 2: case 3: case 4: case 5: return 3;
    case 17: return 4;
    case 16: return 6;
    case 21: case 22: return 9;
    case 18: case 19: case 20: return 10;
    default: return 100; /* written as a call */
    }
}

static const char *infix(uint32_t token) {
    switch (token) {
    case 0: return "<";
    case 1: return "<=";
    case 2: return ">";
    case 3: return ">=";
    case 4: return "==";
    case 5: return "~=";
    case 8: return "and";
    case 9: return "or";
    case 16: return "&";
    case 17: return "|";
    case 18: return "*";
    case 19: return "/";
    case 20: return "%";
    case 21: return "+";
    case 22: return "-";
    default: return NULL;
    }
}

static const char *call_form(uint32_t token) {
    switch (token) {
    case 6: return "op_and";
    case 7: return "op_or";
    case 10: return "assign";
    case 11: return "op_mul";
    case 12: return "op_div";
    case 13: return "op_mod";
    case 14: return "op_add";
    case 15: return "op_sub";
    default: return NULL;
    }
}

/* A float as Lua writes it, so that it reads back to the same bits; 0 when it cannot be
 * (infinities, NaNs). */
static int write_float(uint32_t bits, char *text, size_t size) {
    float f;
    memcpy(&f, &bits, 4);
    if (isnan(f) || isinf(f)) {
        return 0;
    }
    if (f == floorf(f) && fabsf(f) < 1e15f) {
        snprintf(text, size, "%.0f", (double)f);
        if (bits == 0x80000000u) {
            snprintf(text, size, "-0.0");
        }
        return 1;
    }
    for (int digits = 1; digits <= 9; digits++) {
        snprintf(text, size, "%.*g", digits, (double)f);
        float back = (float)strtod(text, NULL);
        uint32_t back_bits;
        memcpy(&back_bits, &back, 4);
        if (back_bits == bits) {
            if (strchr(text, '.') == NULL && strchr(text, 'e') == NULL) {
                strncat(text, ".0", size - strlen(text) - 1);
            }
            return 1;
        }
    }
    return 0;
}

static const char *const variable_names[] = {"gold", "title_points", "hp_vyse", "hp_aika", "hp_fina",
                                             "hp_drachma", "hp_enrique", "hp_gilder", NULL, "answer"};
static const char *const party_names[] = {"vyse", "aika", "fina", "drachma", "enrique", "gilder"};

static int write_node(const Tree *t, int index, FsBuffer *out);

static int write_child(const Tree *t, int child, int parent_precedence, int right, FsBuffer *out) {
    int p = precedence(&t->nodes[child]);
    int wrap = right ? p <= parent_precedence : p < parent_precedence;
    if (wrap) {
        fs_buffer_add(out, "(", 1);
    }
    int ok = write_node(t, child, out);
    if (wrap) {
        fs_buffer_add(out, ")", 1);
    }
    return ok;
}

static int write_node(const Tree *t, int index, FsBuffer *out) {
    const ENode *n = &t->nodes[index];
    char text[48];
    switch (n->kind) {
    case E_NUM:
        if (!write_float(n->value, text, sizeof(text))) {
            fs_buffer_printf(out, "float_bits(0x%08X)", n->value);
            return 1;
        }
        fs_buffer_printf(out, "%s", text);
        return 1;
    case E_IMM: {
        int whole = (int16_t)(n->value >> 8 & 0xFFFF);
        if ((n->value & 0xFF) != 0) {
            fs_buffer_printf(out, "imm(%d, %u)", whole, n->value & 0xFF);
        } else {
            fs_buffer_printf(out, "imm(%d)", whole);
        }
        return 1;
    }
    case E_VAR:
        if (n->value < 10 && variable_names[n->value] != NULL) {
            fs_buffer_printf(out, "var.%s", variable_names[n->value]);
        } else {
            fs_buffer_printf(out, "var.v%u", n->value);
        }
        return 1;
    case E_TBL:
        fs_buffer_printf(out, "tbl.t%u", n->value);
        return 1;
    case E_BYTE:
        fs_buffer_printf(out, "byte.b%u", n->value);
        return 1;
    case E_FLAG:
        fs_buffer_printf(out, "flag(flags.f%04X)", n->value);
        return 1;
    case E_OP: {
        const char *op = infix(n->token);
        if (op != NULL) {
            int p = precedence(n);
            if (!write_child(t, n->left, p, 0, out)) {
                return 0;
            }
            fs_buffer_printf(out, " %s ", op);
            return write_child(t, n->right, p, 1, out);
        }
        fs_buffer_printf(out, "%s(", call_form(n->token));
        if (!write_node(t, n->left, out)) {
            return 0;
        }
        fs_buffer_add(out, ", ", 2);
        if (!write_node(t, n->right, out)) {
            return 0;
        }
        fs_buffer_add(out, ")", 1);
        return 1;
    }
    default:
        return 0;
    }
}

static void write_rpn(const uint32_t *w, uint32_t n, FsBuffer *out) {
    fs_buffer_add(out, "rpn{", 4);
    for (uint32_t i = 0; i < n; i++) {
        fs_buffer_printf(out, i ? ", 0x%X" : "0x%X", w[i]);
    }
    fs_buffer_add(out, "}", 1);
}

/* An X operand (or a frame's words) as Lua: type is the API's letter for it. */
static void write_operand(Decompiler *d, const uint32_t *w, uint32_t n, int sentinel, char type, FsBuffer *out) {
    if (sentinel) {
        static const char *const names[] = {"none", "ground", "unset", "unset2"};
        static const uint32_t words[] = {0x7F7FFFFFu, 0x00800000u, 0x7FFFFFFFu, 0x7FFFFFFEu};
        for (int i = 0; i < 4; i++) {
            if (w[0] == words[i]) {
                fs_buffer_add(out, names[i], strlen(names[i]));
                return;
            }
        }
    }
    static Tree t;
    if (n == 0 || !build_tree(w, n, &t)) {
        write_rpn(w, n, out);
        d->out->raw++;
        return;
    }
    const ENode *root = &t.nodes[t.root];
    if (root->kind == E_IMM && type == 'i' && (root->value & 0xFF) == 0) {
        fs_buffer_printf(out, "%d", (int16_t)(root->value >> 8 & 0xFFFF));
        return;
    }
    if (root->kind == E_NUM) {
        float f;
        memcpy(&f, &root->value, 4);
        int whole = f == floorf(f) && f >= 0 && f <= 16777215.0f && root->value != 0x80000000u;
        char text[48];
        if (type == 'i' && write_float(root->value, text, sizeof(text))) {
            fs_buffer_printf(out, "num(%s)", text);
            return;
        }
        if (type == 'o' && whole) {
            unsigned id = (unsigned)f;
            if (id >= 30000 && id <= 30005) {
                fs_buffer_printf(out, "party.%s", party_names[id - 30000]);
            } else {
                fs_buffer_printf(out, "obj.o%u", id);
            }
            return;
        }
        if (type == 'f' && whole) {
            fs_buffer_printf(out, "flags.f%04X", (unsigned)f);
            return;
        }
    }
    size_t mark = out->length;
    if (!write_node(&t, t.root, out)) {
        out->length = mark;
        write_rpn(w, n, out);
        d->out->raw++;
    }
}

static uint32_t *operand_words(const Decompiler *d, const FsOperand *op, uint32_t skip, uint32_t *count) {
    static uint32_t words[1024];
    uint32_t n = op->words > skip ? op->words - skip : 0;
    if (n > 1024) {
        n = 1024;
    }
    for (uint32_t i = 0; i < n; i++) {
        words[i] = fs_word(d->s, op->at + 4 * (i + skip));
    }
    *count = n;
    return words;
}

static void write_x(Decompiler *d, const FsOperand *op, char type, uint32_t skip, FsBuffer *out) {
    uint32_t n;
    uint32_t *w = operand_words(d, op, skip, &n);
    write_operand(d, w, n, op->sentinel, type, out);
}

/* --------------------------------------------------------------------------- */
/* Statements */

static void indent(FsBuffer *out, int depth) {
    for (int i = 0; i < depth; i++) {
        fs_buffer_add(out, "  ", 2);
    }
}

static const char *message_key_at(const Decompiler *d, uint32_t at) {
    const FsIns *ins = fs_ins_at(d->s, at);
    if (ins == NULL || !ins->message) {
        return NULL;
    }
    return d->message_key[ins - d->s->ins];
}

static char *inline_text(Decompiler *d, uint32_t at) {
    const uint8_t *text = d->s->data + at;
    size_t length = strlen((const char *)text);
    for (size_t i = 0; i < d->out->messages.count; i++) {
        const FsMessage *m = &d->out->messages.items[i];
        if (m->inline_text && m->length == length && memcmp(m->text, text, length) == 0) {
            return m->key;
        }
    }
    char key[32];
    snprintf(key, sizeof(key), "inline_%d", ++d->inline_count);
    while (fs_messages_find(&d->out->messages, key) != NULL) {
        snprintf(key, sizeof(key), "inline_%d", ++d->inline_count);
    }
    FsMessage *m = fs_messages_add(&d->out->messages, key, NULL, text, length, NULL, 0);
    m->inline_text = 1;
    return m->key;
}

static void write_string(Decompiler *d, const FsOperand *op, FsBuffer *out) {
    if (!op->valid) {
        fail(d, "a string outside the file", "", op->at);
        return;
    }
    const char *value = (const char *)d->s->data + op->value;
    const char *ident = op->kind == 'S' ? fs_strings_intern(d->strings, value) : NULL;
    if (ident != NULL) {
        fs_buffer_printf(out, "files.%s", ident);
    } else {
        fs_buffer_printf(out, "text.%s", inline_text(d, op->value));
    }
}

/* A jump target written as a name: a label in this region, or a function. */
static void write_target(Decompiler *d, const FsOperand *op, FsBuffer *out, long from) {
    long t = op->valid ? code_at(d, op->value) : -1;
    if (t < 0) {
        fail(d, "a jump to something that is not code", "", op->at);
        return;
    }
    if (d->region_of[t] == d->region_of[from] && d->region_name[t] == NULL) {
        d->needs_label[t] = 1;
        fs_buffer_printf(out, "L%05X", d->code[t]->at - d->s->body);
    } else if (d->region_name[t] != NULL) {
        fs_buffer_printf(out, "%s", d->region_name[t]);
    } else {
        fail(d, "a jump into the middle of another function", "", op->at);
    }
}

static uint32_t write_layout(Decompiler *d, const FsIns *ins, const char *layout, const char *types, uint32_t i,
                             int *first, FsBuffer *out, long from);

/* A repeated group as one table: `{a, b, c}` when the group is one operand, otherwise one
 * row per line, `{\n  {a, b},\n  {c, d},\n}`. Lua takes at most about 250 arguments in a
 * call, and the route commands carry hundreds of operands. */
static uint32_t write_group(Decompiler *d, const FsIns *ins, const char *group, const char *types, uint32_t count,
                            uint32_t i, FsBuffer *out, long from) {
    size_t size = 0;
    for (const char *q = group; *q != 0; q++) {
        size += strchr("XSTRWJ", *q) != NULL;
    }
    fs_buffer_add(out, "{", 1);
    for (uint32_t n = 0; n < count && !d->failed; n++) {
        int first = 1;
        if (size == 1) {
            if (n > 0) {
                fs_buffer_add(out, ", ", 2);
            }
            i = write_layout(d, ins, group, types, i, &first, out, from);
            continue;
        }
        fs_buffer_add(out, "\n", 1);
        indent(out, d->depth + 1);
        fs_buffer_add(out, "{", 1);
        i = write_layout(d, ins, group, types, i, &first, out, from);
        fs_buffer_add(out, "},", 2);
    }
    if (size != 1 && count > 0) {
        fs_buffer_add(out, "\n", 1);
        indent(out, d->depth);
    }
    fs_buffer_add(out, "}", 1);
    return i;
}

/* Generic operands from a layout; returns the next operand index. */
static uint32_t write_layout(Decompiler *d, const FsIns *ins, const char *layout, const char *types, uint32_t i,
                             int *first, FsBuffer *out, long from) {
    const char *p = layout;
    while (*p != 0 && *p != ')' && !d->failed) {
        char kind = *p;
        if (kind == 'N' || kind == 'C') {
            /* The count is implicit: the group's table says it. C's group is the P(...)
             * further on, after the letters between them. */
            uint32_t count = operand(d, ins, i++)->value;
            const char *open = strchr(p, '(');
            const char *close = strchr(open, ')');
            if (kind == 'C') {
                char fixed[32];
                size_t k = 0;
                for (const char *q = p + 1; q < open - 1 && k + 1 < sizeof(fixed); q++) {
                    fixed[k++] = *q;
                }
                fixed[k] = 0;
                i = write_layout(d, ins, fixed, types + (p + 1 - layout), i, first, out, from);
            }
            char group[32];
            size_t g = (size_t)(close - open - 1);
            memcpy(group, open + 1, g);
            group[g] = 0;
            if (!*first) {
                fs_buffer_add(out, ", ", 2);
            }
            *first = 0;
            i = write_group(d, ins, group, types + (open + 1 - layout), count, i, out, from);
            p = close + 1;
            continue;
        }
        if (strchr("XSTRWJ", kind) == NULL) {
            p++;
            continue;
        }
        const FsOperand *op = operand(d, ins, i++);
        if (!*first) {
            fs_buffer_add(out, ", ", 2);
        }
        *first = 0;
        switch (kind) {
        case 'X':
            write_x(d, op, types[p - layout], 0, out);
            break;
        case 'W':
            if (op->value == 0xFFFFFFFFu && special_of(d, ins) == FS_SPECIAL_SWITCH) {
                fs_buffer_add(out, "default", 7);
            } else {
                fs_buffer_printf(out, op->value < 10 ? "%u" : "0x%X", op->value);
            }
            break;
        case 'J':
            write_target(d, op, out, from);
            break;
        case 'R': {
            const char *key = op->valid ? message_key_at(d, op->value) : NULL;
            if (key == NULL) {
                fail(d, "a message offset that is not a message", "", op->at);
                return i;
            }
            fs_buffer_printf(out, "text.%s", key);
            break;
        }
        default:
            write_string(d, op, out);
            break;
        }
        p++;
    }
    return i;
}

/* A setter's expression as `x = E` or `x = x + E`; 0 when it has neither shape. */
static int write_setter(Decompiler *d, const FsIns *ins, FsBuffer *out) {
    const FsOperand *op = operand(d, ins, 0);
    if (op->sentinel || ins->marker) {
        return 0;
    }
    uint32_t n;
    uint32_t *w = operand_words(d, op, 0, &n);
    static Tree t;
    if (n == 0 || !build_tree(w, n, &t)) {
        return 0;
    }
    int special = special_of(d, ins);
    uint32_t want = special == FS_SPECIAL_SET_VAR ? 0x50u : special == FS_SPECIAL_SET_BYTE ? 0x10u : 0x40u;
    if (w[0] >> 24 != want) {
        return 0;
    }
    const ENode *root = &t.nodes[t.root];
    if (root->kind != E_OP) {
        return 0;
    }
    const ENode *left = &t.nodes[root->left];
    if (left->token != w[0] || left->kind == E_NUM) {
        return 0;
    }
    static const uint32_t compounds[] = {6, 7, 11, 12, 13, 14, 15};
    static const uint32_t ordinary[] = {16, 17, 18, 19, 20, 21, 22};
    if (!write_node(&t, root->left, out)) {
        return 0;
    }
    if (root->token == 10) {
        fs_buffer_add(out, " = ", 3);
        const ENode *value = &t.nodes[root->right];
        int wrap = 0;
        if (value->kind == E_OP && value->left >= 0 && t.nodes[value->left].token == w[0] &&
            t.nodes[value->left].kind != E_NUM) {
            for (int i = 0; i < 7; i++) {
                wrap |= value->token == ordinary[i];
            }
        }
        if (wrap) {
            fs_buffer_add(out, "(", 1);
        }
        int ok = write_node(&t, root->right, out);
        if (wrap) {
            fs_buffer_add(out, ")", 1);
        }
        return ok;
    }
    for (int i = 0; i < 7; i++) {
        if (root->token == compounds[i]) {
            fs_buffer_add(out, " = ", 3);
            write_node(&t, root->left, out);
            ENode as_ordinary = *root;
            as_ordinary.token = ordinary[i];
            int p = precedence(&as_ordinary);
            fs_buffer_printf(out, " %s ", infix(ordinary[i]));
            return write_child(&t, root->right, p, 1, out);
        }
    }
    return 0;
}

/* One instruction as a statement (no newline). */
static void write_command(Decompiler *d, const FsIns *ins, FsBuffer *out, long from) {
    const FsOp *op = &d->s->table->op[ins->opcode];
    int special = op->special;
    if (special == FS_SPECIAL_SET_VAR || special == FS_SPECIAL_SET_BYTE || special == FS_SPECIAL_SET_TABLE) {
        size_t mark = out->length;
        if (write_setter(d, ins, out)) {
            return;
        }
        out->length = mark;
        fs_buffer_printf(out, "%s%s(", ins->marker ? "go." : "", op->name);
        write_x(d, operand(d, ins, 0), 'n', 0, out);
        fs_buffer_add(out, ")", 1);
        return;
    }
    if (special == FS_SPECIAL_LATER) {
        fs_buffer_printf(out, "%slater(", ins->marker ? "go." : "");
        write_x(d, operand(d, ins, 0), 'n', 0, out);
        fs_buffer_add(out, ", function() ", 13);
        const FsIns *inner = NULL;
        for (size_t i = 0; i < d->s->ins_count; i++) {
            if (d->s->ins[i].inner && d->s->ins[i].at == ins->payload) {
                inner = &d->s->ins[i];
                break;
            }
        }
        int inner_special = inner != NULL ? special_of(d, inner) : 0;
        if (inner == NULL || inner->marker ||
            (inner_special != FS_SPECIAL_NONE && inner_special != FS_SPECIAL_SET_VAR &&
             inner_special != FS_SPECIAL_SET_BYTE && inner_special != FS_SPECIAL_SET_TABLE)) {
            fail(d, "a payload this cannot write as later(...)", "", ins->at);
            return;
        }
        for (uint32_t i = 0; i < inner->count; i++) {
            if (operand(d, inner, i)->kind == 'J') {
                fail(d, "a payload with a jump", "", ins->at);
                return;
            }
        }
        write_command(d, inner, out, from);
        fs_buffer_add(out, " end)", 5);
        return;
    }
    if (special != FS_SPECIAL_NONE) {
        fail(d, "an instruction this cannot write here (%s)", op->name, ins->at);
        return;
    }
    fs_buffer_printf(out, "%s%s(", ins->marker ? "go." : "", op->name);
    const char *layout = op->layout;
    const char *types = op->types;
    int first = 1;
    if (layout[0] == '!') {
        fs_buffer_add(out, ")", 1);
        return;
    }
    if (strcmp(layout, "#A") == 0) {
        write_x(d, operand(d, ins, 0), types[0], 0, out);
        const FsOperand *count = operand(d, ins, 1);
        if (count->value == 0x10000u) {
            fs_buffer_add(out, ", all", 5);
        }
        for (uint32_t i = 2; i < ins->count; i++) {
            fs_buffer_add(out, ", ", 2);
            write_x(d, operand(d, ins, i), types[1], 0, out);
        }
        fs_buffer_add(out, ")", 1);
        return;
    }
    if (layout[0] == '#') {
        fail(d, "an instruction this cannot write (%s)", op->name, ins->at);
        return;
    }
    uint32_t i = 0;
    if (layout[0] == '@') {
        if (ins->opcode <= 22) {
            fail(d, "an @ layout on an operator's opcode (%s)", op->name, ins->at);
            return;
        }
        write_x(d, operand(d, ins, 0), types[1], 1, out);
        first = 0;
        i = 1;
        layout += 2;
        types += 2;
    }
    i = write_layout(d, ins, layout, types, i, &first, out, from);
    fs_buffer_add(out, ")", 1);
}

static void emit_block(Decompiler *d, long lo, long hi, int depth, long loop_end, int end_label);

/* Whether every jump into [b0, b1) comes from inside it (but the construct's own, `own`
 * from `owner`). */
static int closed(const Decompiler *d, long b0, long b1, long owner, long own) {
    for (long t = b0; t < b1; t++) {
        for (long k = d->incoming_first[t]; k < d->incoming_first[t + 1]; k++) {
            long src = d->incoming[k];
            if ((src < b0 || src >= b1) && !(src == owner && t == own)) {
                return 0;
            }
        }
    }
    return 1;
}

static long jump_target(const Decompiler *d, const FsIns *ins, uint32_t index) {
    const FsOperand *op = operand(d, ins, index);
    return op->kind == 'J' && op->valid ? code_at(d, op->value) : -1;
}

static int plain(const Decompiler *d, const FsIns *ins, int special) {
    return !ins->marker && special_of(d, ins) == special;
}

/* After an instruction: a message it falls into. */
static void after(Decompiler *d, const FsIns *ins, int depth) {
    if (ins->falls) {
        const char *key = message_key_at(d, ins->end);
        if (key != NULL) {
            indent(d->lua, depth);
            fs_buffer_printf(d->lua, "fall_into(text.%s)\n", key);
        }
    }
}

static void write_label(Decompiler *d, long k, int depth) {
    if (d->labels_known && d->needs_label[k]) {
        indent(d->lua, depth > 0 ? depth - 1 : 0);
        fs_buffer_printf(d->lua, "::L%05X::\n", d->code[k]->at - d->s->body);
    }
}

enum { SHAPE_NONE, SHAPE_THEN, SHAPE_OPEN, SHAPE_ELSE, SHAPE_WHILE };

/*
 * The shape of the if at i, in a block that ends at hi, as the original compiler emitted it:
 *   THEN   if(E -> L); body; goto L; L:            if E then body end
 *   OPEN   if(E -> L); body (does not fall); L:    the same: its goto L was dead code
 *   ELSE   if(E -> L); body; goto T; L: other; T:  if E then body else other end
 *   WHILE  i: if(E -> L); body; goto i; L:         while E do body end
 * NONE when the jumps have another shape, or something outside jumps into a body (a label
 * there would not be visible to it in Lua).
 */
static int decide(const Decompiler *d, long i, long hi, long *L_out, long *T_out) {
    long L = jump_target(d, d->code[i], 1);
    *L_out = L;
    *T_out = -1;
    if (L <= i + 1 || L > hi || L >= d->count || !closed(d, i + 1, L, -1, -1)) {
        return SHAPE_NONE;
    }
    const FsIns *g = d->code[L - 1];
    long T = plain(d, g, FS_SPECIAL_GOTO) ? jump_target(d, g, 0) : -1;
    *T_out = T;
    if (T == L) {
        return SHAPE_THEN;
    }
    if (T > L && T <= hi && T < d->count && closed(d, L, T, i, L)) {
        return SHAPE_ELSE;
    }
    if (T == i) {
        return SHAPE_WHILE;
    }
    if (!(g->falls && code_at(d, g->end) == L)) {
        return SHAPE_OPEN;
    }
    return SHAPE_NONE;
}

static void emit_block(Decompiler *d, long lo, long hi, int depth, long loop_end, int end_label);

/* Writes the structured if at i; returns where the block goes on. */
static long write_if(Decompiler *d, long i, long hi, int depth, long loop_end, int shape, long L, long T) {
    FsBuffer *out = d->lua;
    long join = shape == SHAPE_ELSE ? T : L;
    if (join == d->region_end) {
        d->join_at_end = 1;
    }
    indent(out, depth);
    fs_buffer_add(out, shape == SHAPE_WHILE ? "while " : "if ", shape == SHAPE_WHILE ? 6 : 3);
    for (;;) {
        write_x(d, operand(d, d->code[i], 0), 'n', 0, out);
        fs_buffer_add(out, shape == SHAPE_WHILE ? " do\n" : " then\n", shape == SHAPE_WHILE ? 4 : 6);
        if (shape == SHAPE_OPEN) {
            emit_block(d, i + 1, L, depth + 1, loop_end, 0);
        } else {
            emit_block(d, i + 1, L - 1, depth + 1, shape == SHAPE_WHILE ? L : loop_end, 1);
        }
        if (shape != SHAPE_ELSE) {
            break;
        }
        /* else if ... end end, written elseif when nothing else jumps to the inner if. */
        long L2, T2;
        int inner = plain(d, d->code[L], FS_SPECIAL_IF) && d->incoming_first[L + 1] - d->incoming_first[L] == 1
                        ? decide(d, L, T, &L2, &T2)
                        : SHAPE_NONE;
        long inner_join = inner == SHAPE_ELSE ? T2 : L2;
        if (inner == SHAPE_NONE || inner == SHAPE_WHILE || inner_join != T) {
            indent(out, depth);
            fs_buffer_add(out, "else\n", 5);
            emit_block(d, L, T, depth + 1, loop_end, 0);
            break;
        }
        indent(out, depth);
        fs_buffer_add(out, "elseif ", 7);
        i = L;
        shape = inner;
        L = L2;
        T = T2;
    }
    indent(out, depth);
    fs_buffer_add(out, "end\n", 4);
    return join;
}

static void emit_block(Decompiler *d, long lo, long hi, int depth, long loop_end, int end_label) {
    FsBuffer *out = d->lua;
    long i = lo;
    while (i < hi && !d->failed) {
        const FsIns *ins = d->code[i];
        write_label(d, i, depth);
        int special = special_of(d, ins);
        if (plain(d, ins, FS_SPECIAL_IF)) {
            long L, T;
            int shape = decide(d, i, hi, &L, &T);
            if (shape != SHAPE_NONE) {
                i = write_if(d, i, hi, depth, loop_end, shape, L, T);
                continue;
            }
            d->out->unstructured++;
            indent(out, depth);
            fs_buffer_add(out, "if not (", 8);
            write_x(d, operand(d, ins, 0), 'n', 0, out);
            fs_buffer_add(out, ") then ", 7);
            const FsOperand *op = operand(d, ins, 1);
            long t = jump_target(d, ins, 1);
            if (t >= 0 && d->region_name[t] != NULL) {
                fs_buffer_printf(out, "jump(%s)", d->region_name[t]);
            } else if (t >= 0) {
                fs_buffer_add(out, "goto ", 5);
                write_target(d, op, out, i);
            } else {
                fail(d, "an if whose target is not code", "", ins->at);
            }
            fs_buffer_add(out, " end\n", 5);
            after(d, ins, depth);
            i++;
            continue;
        }
        if (ins->marker && (special == FS_SPECIAL_IF || special == FS_SPECIAL_GOTO || special == FS_SPECIAL_SWITCH ||
                            special == FS_SPECIAL_RETURN || special == FS_SPECIAL_FRAME)) {
            fail(d, "a chained control-flow instruction", "", ins->at);
            return;
        }
        indent(out, depth);
        switch (special) {
        case FS_SPECIAL_GOTO: {
            const FsOperand *op = operand(d, ins, 0);
            long t = jump_target(d, ins, 0);
            if (!op->valid) {
                fs_buffer_printf(out, "jump_word(0x%08X)\n", op->raw);
            } else if (t >= 0 && t == loop_end) {
                fs_buffer_add(out, "break\n", 6);
            } else if (t >= 0 && d->region_name[t] != NULL) {
                fs_buffer_printf(out, "jump(%s)\n", d->region_name[t]);
            } else {
                fs_buffer_add(out, "goto ", 5);
                write_target(d, op, out, i);
                fs_buffer_add(out, "\n", 1);
            }
            break;
        }
        case FS_SPECIAL_CALL: {
            long t = jump_target(d, ins, 0);
            if (t < 0 || d->region_name[t] == NULL) {
                fail(d, "a call that does not land on a function", "", ins->at);
                return;
            }
            if (ins->marker) {
                fs_buffer_printf(out, "go.call(%s)\n", d->region_name[t]);
            } else {
                fs_buffer_printf(out, "%s()\n", d->region_name[t]);
            }
            break;
        }
        case FS_SPECIAL_RETURN: {
            int more = i + 1 < hi || (end_label && d->needs_label[hi]);
            fs_buffer_add(out, more ? "do return end\n" : "return\n", more ? 14 : 7);
            break;
        }
        case FS_SPECIAL_SWITCH: {
            fs_buffer_add(out, "switch(", 7);
            write_x(d, operand(d, ins, 0), 'n', 0, out);
            for (uint32_t k = 2; k + 1 < ins->count; k += 2) {
                fs_buffer_add(out, ", ", 2);
                const FsOperand *tag = operand(d, ins, k);
                if (tag->value == 0xFFFFFFFFu) {
                    fs_buffer_add(out, "default", 7);
                } else {
                    fs_buffer_printf(out, tag->value < 10 ? "%u" : "0x%X", tag->value);
                }
                fs_buffer_add(out, ", ", 2);
                write_target(d, operand(d, ins, k + 1), out, i);
            }
            fs_buffer_add(out, ")\n", 2);
            break;
        }
        case FS_SPECIAL_FRAME: {
            const FsOperand *op = operand(d, ins, 0);
            uint32_t n;
            uint32_t *w = operand_words(d, op, 0, &n);
            if (n == 0) {
                fs_buffer_add(out, "available()\n", 12);
            } else {
                fs_buffer_add(out, "available(", 10);
                int sentinel = n == 1 && (w[0] == 0x7F7FFFFFu || w[0] == 0x00800000u || w[0] == 0x7FFFFFFFu ||
                                          w[0] == 0x7FFFFFFEu);
                write_operand(d, w, n, sentinel, 'n', out);
                fs_buffer_add(out, ")\n", 2);
            }
            break;
        }
        default:
            d->depth = depth;
            write_command(d, ins, out, i);
            fs_buffer_add(out, "\n", 1);
            break;
        }
        after(d, ins, depth);
        i++;
    }
    if (end_label && !d->failed) {
        write_label(d, hi, depth + 1);
    }
}

/* --------------------------------------------------------------------------- */
/* The script */

static int default_frame(const Decompiler *d, const FsIns *ins) {
    const FsOperand *op = operand(d, ins, 0);
    return op->words == 2 && fs_word(d->s, op->at) == fs_default_frame[0] &&
           fs_word(d->s, op->at + 4) == fs_default_frame[1];
}

static void write_function(Decompiler *d, long start, long end) {
    FsBuffer *out = d->lua;
    const FsIns *first = d->code[start];
    int entry = d->region_entry[start];
    if (d->labels_known) {
        fs_buffer_printf(out, "\n%sfunction %s()\n", entry ? "" : "local ", d->region_name[start]);
    }
    d->region_end = end;
    d->join_at_end = 0;
    long lo = start;
    if (entry) {
        int second_frame = start + 1 < end && plain(d, d->code[start + 1], FS_SPECIAL_FRAME);
        if (plain(d, first, FS_SPECIAL_FRAME) && default_frame(d, first) && !second_frame) {
            lo++; /* the compiler writes the default frame */
            after(d, first, 1);
        } else if (!plain(d, first, FS_SPECIAL_FRAME)) {
            fail(d, "an entry that does not start with a frame", "", first->at);
            return;
        }
    }
    emit_block(d, lo, end, 1, -1, 0);
    const FsIns *last = d->code[end - 1];
    long next = end < d->count ? end : -1;
    if (next >= 0 && (d->join_at_end || (last->falls && code_at(d, last->end) == next))) {
        fs_buffer_printf(out, "  fall_into(%s)\n", d->region_name[next]);
    } else if (d->join_at_end || (last->falls && message_key_at(d, last->end) == NULL)) {
        fail(d, "a function that runs off the end of the code", "", last->at);
    }
    if (d->labels_known) {
        fs_buffer_add(out, "end\n", 4);
    }
}

static int by_offset(const void *a, const void *b) {
    const FsIns *const *x = a, *const *y = b;
    return (*x)->at < (*y)->at ? -1 : (*x)->at > (*y)->at;
}

int fs_decompile(const FsScript *s, const char *script, FsStrings *strings, FsDecompiled *out, char *error,
                 size_t size) {
    memset(out, 0, sizeof(*out));
    Decompiler d;
    memset(&d, 0, sizeof(d));
    d.s = s;
    d.strings = strings;
    d.out = out;
    d.error = error;
    d.error_size = size;
    d.script = script;
    if (size) {
        error[0] = 0;
    }
    if (s->problems != 0) {
        snprintf(error, size, "the script does not decode cleanly: %s", s->problem);
        /* The two retail scripts whose goto the game mangles still convert: their jump is
         * kept as its word (jump_word). Anything else stops here. */
        if (strstr(s->problem, "jump outside the script body") == NULL) {
            return 0;
        }
        error[0] = 0;
    }
    d.code = calloc(s->ins_count + 1, sizeof(FsIns *));
    d.code_of = calloc(s->ins_count + 1, sizeof(long));
    d.message_key = calloc(s->ins_count + 1, sizeof(char *));
    for (size_t i = 0; i < s->ins_count; i++) {
        d.code_of[i] = -1;
        if (!s->ins[i].inner && !s->ins[i].message) {
            d.code_of[i] = d.count;
            d.code[d.count++] = &s->ins[i];
        }
    }
    long n = d.count;
    d.region_of = calloc((size_t)n + 1, sizeof(long));
    d.region_name = calloc((size_t)n + 1, sizeof(char *));
    d.region_entry = calloc((size_t)n + 1, sizeof(int));
    d.needs_label = calloc((size_t)n + 2, 1);
    d.incoming_first = calloc((size_t)n + 2, sizeof(long));
    char *start = calloc((size_t)n + 1, 1);
    char **taken = calloc((size_t)s->entry_count + (size_t)n + 1, sizeof(char *));
    size_t taken_count = 0;
    FsBuffer renames = {0};

    /* Entries: functions and messages, named. */
    for (uint32_t e = 0; e < s->entry_count && !d.failed; e++) {
        const FsEntry *entry = &s->entries[e];
        const FsIns *ins = fs_ins_at(s, entry->offset);
        if (entry->flags != 0) {
            fail(&d, "an entry with flag bits (%s)", entry->name, entry->offset);
            break;
        }
        if (ins == NULL) {
            fail(&d, "an entry that is not an instruction (%s)", entry->name, entry->offset);
            break;
        }
        if (ins->message) {
            size_t index = (size_t)(ins - s->ins);
            if (d.message_key[index] != NULL) {
                fail(&d, "two entries name one message (%s)", entry->name, entry->offset);
                break;
            }
            char **keys = calloc(out->messages.count + 1, sizeof(char *));
            for (size_t k = 0; k < out->messages.count; k++) {
                keys[k] = out->messages.items[k].key;
            }
            char *key = lua_name(&d, entry->name, keys, out->messages.count, 0);
            free(keys);
            const uint8_t *text = s->data + ins->text;
            const FsOperand *frame = operand(&d, ins, 0);
            uint32_t words[256];
            uint32_t count = frame->words < 256 ? frame->words : 256;
            for (uint32_t w = 0; w < count; w++) {
                words[w] = fs_word(s, frame->at + 4 * w);
            }
            fs_messages_add(&out->messages, key, entry->name, text, strlen((const char *)text), words, count);
            d.message_key[index] = out->messages.items[out->messages.count - 1].key;
            free(key);
            continue;
        }
        long k = d.code_of[ins - s->ins];
        if (k < 0) {
            fail(&d, "an entry inside a payload (%s)", entry->name, entry->offset);
            break;
        }
        if (d.region_name[k] != NULL) {
            fail(&d, "two entries name one place (%s)", entry->name, entry->offset);
            break;
        }
        char *name = lua_name(&d, entry->name, taken, taken_count, 1);
        taken[taken_count++] = name;
        d.region_name[k] = name;
        d.region_entry[k] = 1;
        start[k] = 1;
        if (strcmp(name, entry->name) != 0) {
            fs_buffer_printf(&renames, "  %s = \"%s\",\n", name, entry->name);
        }
    }

    /* Calls land on functions; so does any jump from another function, until nothing changes. */
    for (long k = 0; k < n; k++) {
        const FsIns *ins = d.code[k];
        if (special_of(&d, ins) == FS_SPECIAL_CALL) {
            long t = jump_target(&d, ins, 0);
            if (t >= 0) {
                start[t] = 1;
            }
        }
    }
    for (int changed = 1; changed && !d.failed;) {
        changed = 0;
        long region = -1;
        for (long k = 0; k < n; k++) {
            if (start[k]) {
                region = k;
            }
            d.region_of[k] = region;
        }
        for (long k = 0; k < n; k++) {
            const FsIns *ins = d.code[k];
            for (uint32_t i = 0; i < ins->count; i++) {
                long t = jump_target(&d, ins, i);
                if (t >= 0 && !start[t] && d.region_of[t] != d.region_of[k]) {
                    start[t] = 1;
                    changed = 1;
                }
            }
        }
    }
    for (long k = 0; k < n; k++) {
        if (start[k] && d.region_name[k] == NULL) {
            char name[16];
            snprintf(name, sizeof(name), "L%05X", d.code[k]->at - s->body);
            d.region_name[k] = copy_string(name);
            taken[taken_count++] = d.region_name[k];
        }
    }
    if (n > 0 && !start[0]) {
        fail(&d, "code before the first function", "", d.code[0]->at);
    }

    /* Jumps into each code item, from the same region (the others land on functions). */
    for (long k = 0; k < n; k++) {
        const FsIns *ins = d.code[k];
        for (uint32_t i = 0; i < ins->count; i++) {
            long t = jump_target(&d, ins, i);
            if (t >= 0 && special_of(&d, ins) != FS_SPECIAL_CALL) {
                d.incoming_first[t + 1]++;
            }
        }
    }
    for (long k = 0; k < n; k++) {
        d.incoming_first[k + 1] += d.incoming_first[k];
    }
    d.incoming = calloc((size_t)d.incoming_first[n] + 1, sizeof(long));
    long *fill = calloc((size_t)n + 1, sizeof(long));
    for (long k = 0; k < n; k++) {
        const FsIns *ins = d.code[k];
        for (uint32_t i = 0; i < ins->count; i++) {
            long t = jump_target(&d, ins, i);
            if (t >= 0 && special_of(&d, ins) != FS_SPECIAL_CALL) {
                d.incoming[d.incoming_first[t] + fill[t]++] = k;
            }
        }
    }
    free(fill);

    /* Two passes: the first finds the labels the second writes. */
    FsBuffer scratch = {0};
    for (int pass = 0; pass < 2 && !d.failed; pass++) {
        d.labels_known = pass == 1;
        d.lua = pass == 0 ? &scratch : &out->lua;
        if (pass == 1) {
            FsBuffer *lua = &out->lua;
            fs_buffer_printf(lua, "-- events/%s.lua: converted from field/%s.sct by --extract-scripts.\n", script, script);
            fs_buffer_printf(lua, "-- Retail data: never commit this file. docs/modding/field-scripts.md has the language.\n");
            fs_buffer_printf(lua, "local text = require \"text/%s\"\n\n", script);
            fs_buffer_printf(lua, "date(%u, %u, %u, %u)\n", s->date[0], s->date[1], s->date[2], s->date[3]);
            if (renames.length != 0) {
                fs_buffer_printf(lua, "entry_names {\n%s}\n", renames.data);
            }
            /* Inline text found in the first pass keeps its keys; start again. */
            d.inline_count = 0;
            for (size_t m = 0; m < out->messages.count; m++) {
                if (out->messages.items[m].inline_text) {
                    d.inline_count++;
                }
            }
            out->raw = 0;
            out->unstructured = 0;
        }
        long k = 0;
        while (k < n && !d.failed) {
            long end = k + 1;
            while (end < n && !start[end]) {
                end++;
            }
            write_function(&d, k, end);
            k = end;
        }
    }
    fs_buffer_free(&scratch);
    fs_buffer_free(&renames);
    free(start);
    for (long k = 0; k < n; k++) {
        if (d.region_name[k] != NULL && !d.region_entry[k]) {
            free(d.region_name[k]);
        }
    }
    for (size_t i = 0; i < taken_count; i++) {
        int region = 0;
        for (long k = 0; k < n; k++) {
            if (d.region_name[k] == taken[i] && !d.region_entry[k]) {
                region = 1;
            }
        }
        if (!region) {
            free(taken[i]);
        }
    }
    free(taken);
    free(d.code);
    free(d.code_of);
    free(d.message_key);
    free(d.region_of);
    free(d.region_name);
    free(d.region_entry);
    free(d.needs_label);
    free(d.incoming_first);
    free(d.incoming);
    (void)by_offset;
    return !d.failed;
}

void fs_decompiled_free(FsDecompiled *d) {
    fs_buffer_free(&d->lua);
    fs_messages_free(&d->messages);
}

/* --------------------------------------------------------------------------- */
/* Text tables */

static int contains(const uint8_t *text, size_t length, const char *pattern) {
    size_t n = strlen(pattern);
    for (size_t i = 0; i + n <= length; i++) {
        if (memcmp(text + i, pattern, n) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Text as a Lua string: a long bracket when it is plain ASCII (the box's backslash codes
 * read as they are), else quoted with escapes. */
static void lua_string(const uint8_t *text, size_t length, FsBuffer *out) {
    int plain = length > 0;
    for (size_t i = 0; i < length; i++) {
        if (text[i] < 0x20 || text[i] >= 0x7F) {
            plain = 0;
        }
    }
    for (int level = 0; plain && level < 8; level++) {
        char close[12];
        close[0] = ']';
        memset(close + 1, '=', (size_t)level);
        close[level + 1] = ']';
        close[level + 2] = 0;
        /* the text may not hold the closing bracket, nor end in what would start it */
        if (contains(text, length, close) || text[length - 1] == ']') {
            if (text[length - 1] == ']') {
                break;
            }
            continue;
        }
        fs_buffer_add(out, "[", 1);
        fs_buffer_add(out, close + 1, (size_t)level);
        fs_buffer_add(out, "[", 1);
        fs_buffer_add(out, text, length);
        fs_buffer_add(out, close, (size_t)level + 2);
        return;
    }
    fs_buffer_add(out, "\"", 1);
    for (size_t i = 0; i < length; i++) {
        uint8_t c = text[i];
        if (c == '\\') {
            fs_buffer_add(out, "\\\\", 2);
        } else if (c == '"') {
            fs_buffer_add(out, "\\\"", 2);
        } else if (c >= 0x20 && c < 0x7F) {
            fs_buffer_add(out, &c, 1);
        } else {
            fs_buffer_printf(out, "\\x%02X", c);
        }
    }
    fs_buffer_add(out, "\"", 1);
}

void fs_messages_write(const FsMessages *m, const char *script, FsBuffer *out) {
    fs_buffer_printf(out, "-- text/%s.lua: the text of field/%s.sct, by message.\n", script, script);
    fs_buffer_printf(out, "-- Retail data: never commit this file.\n");
    fs_buffer_printf(out, "return {\n");
    for (size_t i = 0; i < m->count; i++) {
        const FsMessage *item = &m->items[i];
        fs_buffer_printf(out, "  %s = { ", item->key);
        if (item->inline_text) {
            fs_buffer_add(out, "inline = true, ", 15);
        }
        if (item->name != NULL && strcmp(item->name, item->key) != 0) {
            fs_buffer_add(out, "name = ", 7);
            lua_string((const uint8_t *)item->name, strlen(item->name), out);
            fs_buffer_add(out, ", ", 2);
        }
        if (!item->inline_text && !(item->frame_words == 2 && item->frame[0] == fs_default_frame[0] &&
                                     item->frame[1] == fs_default_frame[1])) {
            fs_buffer_add(out, "frame = {", 9);
            for (size_t w = 0; w < item->frame_words; w++) {
                fs_buffer_printf(out, w ? ", 0x%X" : " 0x%X", item->frame[w]);
            }
            fs_buffer_add(out, " }, ", 4);
        }
        char speaker[64];
        size_t rest = fs_speaker_split(item->text, item->length, speaker, sizeof(speaker));
        if (rest != 0) {
            fs_buffer_add(out, "speaker = ", 10);
            lua_string((const uint8_t *)speaker, strlen(speaker), out);
            fs_buffer_add(out, ", ", 2);
            lua_string(item->text + rest, item->length - rest, out);
        } else {
            lua_string(item->text, item->length, out);
        }
        fs_buffer_add(out, " },\n", 4);
    }
    fs_buffer_add(out, "}\n", 2);
}
