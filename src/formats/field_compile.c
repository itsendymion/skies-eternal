/*
 * The field-script compiler: Lua (the subset docs/modding/field-scripts.md describes) to the
 * bytecode the game's interpreter runs (field_script.h; decision 0024).
 *
 * The code is laid out in the order the functions and statements are written, as the
 * original compiler laid out its source: an entry function starts with its frame (the
 * default `available(1)` unless it writes one), `if`/`else`/`while` become the jumps the
 * original compiler emitted for them (a trailing goto after every then-block, a goto back
 * at the end of a loop), and a function that does not end in a return or jump says which
 * function it falls into, which must come next. Messages go after the code, unless
 * `fall_into(text.x)` places one; strings after the messages.
 */

#include "field_script.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME 64

enum { T_EOF, T_NAME, T_NUMBER, T_STRING, T_SYMBOL };

typedef struct Token {
    int kind;
    int line;
    char symbol[4];
    char *text;   /* T_NAME: the name; T_STRING: the bytes */
    size_t length;
    double number;
    int integer;  /* written without a fraction or exponent */
} Token;

enum { N_NUMBER, N_NAME, N_FIELD, N_CALL, N_TABLE, N_BINARY, N_FUNCTION };

struct Block;

typedef struct Node {
    int kind;
    int line;
    int paren;
    int go;          /* N_CALL written go.name(...) */
    double number;
    int integer;
    const char *name;  /* N_NAME, N_FIELD's table, N_CALL's callee */
    const char *field; /* N_FIELD */
    int op;            /* N_BINARY: the token of the ordinary operator */
    struct Node *left, *right;
    struct Node **items; /* N_CALL arguments, N_TABLE items */
    int count;
    struct Block *body;  /* N_FUNCTION */
} Node;

enum { S_LABEL, S_GOTO, S_BREAK, S_RETURN, S_IF, S_IFNOT, S_WHILE, S_ASSIGN, S_CALL };

typedef struct Stmt {
    int kind;
    int line;
    const char *name; /* S_LABEL, S_GOTO */
    Node *expr;       /* the condition, the assigned value, or the call */
    Node *target;     /* S_ASSIGN: the field; S_IFNOT: the jump (a name or a call) */
    struct Block *then, *orelse;
} Stmt;

typedef struct Block {
    Stmt **items;
    int count;
    int capacity;
} Block;

typedef struct Function {
    const char *name;
    int local;
    int line;
    Block *body;
    int label; /* its start */
} Function;

typedef struct Fixup {
    uint32_t at;   /* the operand word, from the body's start */
    int label;
    int kind;      /* 'J' masked, 'G' a goto (range-checked), 'S' unmasked */
    int line;
} Fixup;

typedef struct Named {
    const char *name;
    int label;
    int function; /* -1: a function's name; else the function the label is in */
} Named;

typedef struct Compiler {
    const FsTable *table;
    const FsStrings *strings;
    const FsMessages *messages;
    const char *source;
    size_t length;
    const char *file;
    char *error;
    size_t error_size;
    int failed;
    /* tokens */
    Token *tokens;
    int token_count;
    int token_capacity;
    int pos;
    /* allocations, freed together */
    void **allocations;
    size_t allocation_count;
    size_t allocation_capacity;
    /* the parse */
    Function *functions;
    int function_count;
    int function_capacity;
    char renames_from[512][MAX_NAME];
    char renames_to[512][17];
    int rename_count;
    uint16_t date[4];
    /* code generation */
    FsBuffer body;
    int32_t *labels; /* positions, -1 unplaced */
    int label_count;
    size_t label_capacity;
    Named *names;
    int name_count;
    size_t name_capacity;
    Fixup *fixups;
    size_t fixup_count;
    size_t fixup_capacity;
    int *message_labels;  /* per message of `messages` */
    int *message_placed;
    int current;          /* the function being emitted */
    int loop_end;         /* the innermost loop's end label, or -1 */
    int falls;            /* whether control reaches the end of what has been emitted */
    int opcode_of[11];    /* the opcode of each special */
    /* the string pool */
    char **pool_text;
    size_t *pool_length;
    int *pool_label;
    size_t pool_count;
    size_t pool_capacity;
} Compiler;

static void fail(Compiler *c, int line, const char *format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 3, 4)))
#endif
    ;

static void fail(Compiler *c, int line, const char *format, ...) {
    if (c->failed) {
        return;
    }
    c->failed = 1;
    char message[400];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    snprintf(c->error, c->error_size, "%s:%d: %s", c->file, line, message);
}

static void *allocate(Compiler *c, size_t size) {
    void *p = calloc(1, size ? size : 1);
    if (p == NULL) {
        abort();
    }
    if (c->allocation_count == c->allocation_capacity) {
        c->allocation_capacity = c->allocation_capacity ? c->allocation_capacity * 2 : 256;
        c->allocations = realloc(c->allocations, c->allocation_capacity * sizeof(void *));
        if (c->allocations == NULL) {
            abort();
        }
    }
    c->allocations[c->allocation_count++] = p;
    return p;
}

static void *grow_array(void *items, size_t *capacity, size_t needed, size_t size) {
    if (needed <= *capacity) {
        return items;
    }
    size_t next = *capacity ? *capacity * 2 : 32;
    while (next < needed) {
        next *= 2;
    }
    items = realloc(items, next * size);
    if (items == NULL) {
        abort();
    }
    *capacity = next;
    return items;
}

/* --------------------------------------------------------------------------- */
/* The lexer */

static int name_start(int ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

static int name_char(int ch) {
    return name_start(ch) || (ch >= '0' && ch <= '9');
}

static Token *new_token(Compiler *c, int kind, int line) {
    size_t capacity = (size_t)c->token_capacity;
    c->tokens = grow_array(c->tokens, &capacity, (size_t)c->token_count + 1, sizeof(Token));
    c->token_capacity = (int)capacity;
    Token *t = &c->tokens[c->token_count++];
    memset(t, 0, sizeof(*t));
    t->kind = kind;
    t->line = line;
    return t;
}

/* The level of a long bracket at `p` ("[[", "[=[", ...), or -1. */
static int long_bracket(const char *p, const char *end) {
    if (p >= end || *p != '[') {
        return -1;
    }
    int level = 0;
    p++;
    while (p < end && *p == '=') {
        level++;
        p++;
    }
    return p < end && *p == '[' ? level : -1;
}

/* Skips a long bracket's content; returns the position after it, or NULL. */
static const char *long_end(const char *p, const char *end, int level, int *line, const char **content,
                            size_t *length) {
    p += level + 2;
    if (p < end && *p == '\r') {
        p++;
    }
    if (p < end && *p == '\n') {
        (*line)++;
        p++;
    }
    *content = p;
    for (; p < end; p++) {
        if (*p == '\n') {
            (*line)++;
        }
        if (*p == ']') {
            const char *q = p + 1;
            int n = 0;
            while (q < end && *q == '=') {
                n++;
                q++;
            }
            if (n == level && q < end && *q == ']') {
                *length = (size_t)(p - *content);
                return q + 1;
            }
        }
    }
    return NULL;
}

static int lex(Compiler *c) {
    const char *p = c->source, *end = c->source + c->length;
    int line = 1;
    while (p < end) {
        char ch = *p;
        if (ch == '\n') {
            line++;
            p++;
            continue;
        }
        if (ch == ' ' || ch == '\t' || ch == '\r') {
            p++;
            continue;
        }
        if (ch == '-' && p + 1 < end && p[1] == '-') {
            p += 2;
            int level = long_bracket(p, end);
            if (level >= 0) {
                const char *content;
                size_t length;
                const char *after = long_end(p, end, level, &line, &content, &length);
                if (after == NULL) {
                    fail(c, line, "unfinished long comment");
                    return 0;
                }
                p = after;
            } else {
                while (p < end && *p != '\n') {
                    p++;
                }
            }
            continue;
        }
        if (name_start((unsigned char)ch)) {
            const char *start = p;
            while (p < end && name_char((unsigned char)*p)) {
                p++;
            }
            Token *t = new_token(c, T_NAME, line);
            t->length = (size_t)(p - start);
            t->text = allocate(c, t->length + 1);
            memcpy(t->text, start, t->length);
            continue;
        }
        if ((ch >= '0' && ch <= '9') || (ch == '.' && p + 1 < end && p[1] >= '0' && p[1] <= '9')) {
            const char *start = p;
            Token *t = new_token(c, T_NUMBER, line);
            if (ch == '0' && p + 1 < end && (p[1] == 'x' || p[1] == 'X')) {
                p += 2;
                unsigned long long value = 0;
                int digits = 0;
                while (p < end && ((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F'))) {
                    int v = *p <= '9' ? *p - '0' : (*p | 0x20) - 'a' + 10;
                    value = value * 16 + (unsigned)v;
                    digits++;
                    p++;
                }
                if (digits == 0 || digits > 16) {
                    fail(c, line, "malformed number");
                    return 0;
                }
                t->number = (double)value;
                t->integer = 1;
            } else {
                int integer = 1;
                while (p < end && ((*p >= '0' && *p <= '9') || *p == '.' || *p == 'e' || *p == 'E' ||
                                   ((*p == '+' || *p == '-') && (p[-1] == 'e' || p[-1] == 'E')))) {
                    if (*p == '.' || *p == 'e' || *p == 'E') {
                        integer = 0;
                    }
                    p++;
                }
                char text[64];
                size_t n = (size_t)(p - start);
                if (n >= sizeof(text)) {
                    fail(c, line, "number too long");
                    return 0;
                }
                memcpy(text, start, n);
                text[n] = 0;
                char *stop;
                t->number = strtod(text, &stop);
                if (*stop != 0) {
                    fail(c, line, "malformed number %s", text);
                    return 0;
                }
                t->integer = integer;
            }
            if (p < end && name_char((unsigned char)*p)) {
                fail(c, line, "malformed number");
                return 0;
            }
            continue;
        }
        if (ch == '"' || ch == '\'') {
            char quote = ch;
            p++;
            FsBuffer bytes = {0};
            while (p < end && *p != quote) {
                if (*p == '\n') {
                    fs_buffer_free(&bytes);
                    fail(c, line, "unfinished string");
                    return 0;
                }
                if (*p != '\\') {
                    fs_buffer_add(&bytes, p, 1);
                    p++;
                    continue;
                }
                p++;
                if (p >= end) {
                    break;
                }
                char e = *p++;
                unsigned char value;
                switch (e) {
                case 'n': value = '\n'; break;
                case 't': value = '\t'; break;
                case 'r': value = '\r'; break;
                case 'a': value = '\a'; break;
                case 'b': value = '\b'; break;
                case 'f': value = '\f'; break;
                case 'v': value = '\v'; break;
                case '\\': value = '\\'; break;
                case '"': value = '"'; break;
                case '\'': value = '\''; break;
                case 'x': {
                    int v = 0;
                    for (int k = 0; k < 2; k++) {
                        char h = p < end ? *p : 0;
                        int d = h >= '0' && h <= '9' ? h - '0' : (h | 0x20) >= 'a' && (h | 0x20) <= 'f' ? (h | 0x20) - 'a' + 10 : -1;
                        if (d < 0) {
                            fs_buffer_free(&bytes);
                            fail(c, line, "malformed \\x escape");
                            return 0;
                        }
                        v = v * 16 + d;
                        p++;
                    }
                    value = (unsigned char)v;
                    break;
                }
                default:
                    if (e >= '0' && e <= '9') {
                        int v = e - '0';
                        for (int k = 0; k < 2 && p < end && *p >= '0' && *p <= '9'; k++) {
                            v = v * 10 + (*p++ - '0');
                        }
                        if (v > 255) {
                            fs_buffer_free(&bytes);
                            fail(c, line, "decimal escape too large");
                            return 0;
                        }
                        value = (unsigned char)v;
                        break;
                    }
                    fs_buffer_free(&bytes);
                    fail(c, line, "unknown escape \\%c", e);
                    return 0;
                }
                fs_buffer_add(&bytes, &value, 1);
            }
            if (p >= end) {
                fs_buffer_free(&bytes);
                fail(c, line, "unfinished string");
                return 0;
            }
            p++;
            Token *t = new_token(c, T_STRING, line);
            t->length = bytes.length;
            t->text = allocate(c, bytes.length + 1);
            if (bytes.length) {
                memcpy(t->text, bytes.data, bytes.length);
            }
            fs_buffer_free(&bytes);
            continue;
        }
        int level = long_bracket(p, end);
        if (level >= 0) {
            const char *content;
            size_t length;
            int start_line = line;
            const char *after = long_end(p, end, level, &line, &content, &length);
            if (after == NULL) {
                fail(c, start_line, "unfinished long string");
                return 0;
            }
            Token *t = new_token(c, T_STRING, start_line);
            t->length = length;
            t->text = allocate(c, length + 1);
            memcpy(t->text, content, length);
            p = after;
            continue;
        }
        static const char *const symbols[] = {"::", "==", "~=", "<=", ">=", "//", "<<", ">>", "..", NULL};
        Token *t = new_token(c, T_SYMBOL, line);
        int matched = 0;
        for (int i = 0; symbols[i] != NULL; i++) {
            if (p + 1 < end && p[0] == symbols[i][0] && p[1] == symbols[i][1]) {
                memcpy(t->symbol, symbols[i], 2);
                p += 2;
                matched = 1;
                break;
            }
        }
        if (!matched) {
            if (strchr("(){}[],.:;=<>+-*/%&|#^~", ch) == NULL) {
                fail(c, line, "unexpected character '%c'", ch);
                return 0;
            }
            t->symbol[0] = ch;
            p++;
        }
    }
    new_token(c, T_EOF, line);
    return 1;
}

/* --------------------------------------------------------------------------- */
/* The parser */

static Token *peek(Compiler *c) {
    return &c->tokens[c->pos];
}

static Token *peek_at(Compiler *c, int ahead) {
    int i = c->pos + ahead;
    return &c->tokens[i < c->token_count ? i : c->token_count - 1];
}

static Token *next(Compiler *c) {
    Token *t = &c->tokens[c->pos];
    if (t->kind != T_EOF) {
        c->pos++;
    }
    return t;
}

static int is_symbol(const Token *t, const char *symbol) {
    return t->kind == T_SYMBOL && strcmp(t->symbol, symbol) == 0;
}

static int is_word(const Token *t, const char *word) {
    return t->kind == T_NAME && strcmp(t->text, word) == 0;
}

static int accept(Compiler *c, const char *symbol) {
    if (is_symbol(peek(c), symbol)) {
        next(c);
        return 1;
    }
    return 0;
}

static int accept_word(Compiler *c, const char *word) {
    if (is_word(peek(c), word)) {
        next(c);
        return 1;
    }
    return 0;
}

static const char *describe(const Token *t) {
    static char text[80];
    switch (t->kind) {
    case T_EOF:
        return "the end of the file";
    case T_NAME:
        snprintf(text, sizeof(text), "'%s'", t->text);
        return text;
    case T_NUMBER:
        return "a number";
    case T_STRING:
        return "a string";
    default:
        snprintf(text, sizeof(text), "'%s'", t->symbol);
        return text;
    }
}

static int expect(Compiler *c, const char *symbol) {
    if (accept(c, symbol)) {
        return 1;
    }
    fail(c, peek(c)->line, "'%s' expected near %s", symbol, describe(peek(c)));
    return 0;
}

static int expect_word(Compiler *c, const char *word) {
    if (accept_word(c, word)) {
        return 1;
    }
    fail(c, peek(c)->line, "'%s' expected near %s", word, describe(peek(c)));
    return 0;
}

static const char *expect_name(Compiler *c) {
    Token *t = peek(c);
    if (t->kind != T_NAME) {
        fail(c, t->line, "a name expected near %s", describe(t));
        return NULL;
    }
    next(c);
    return t->text;
}

static int keyword(const char *name) {
    static const char *const words[] = {"and", "break", "do", "else", "elseif", "end", "false", "for",
                                        "function", "goto", "if", "in", "local", "nil", "not", "or",
                                        "repeat", "return", "then", "true", "until", "while", NULL};
    for (int i = 0; words[i] != NULL; i++) {
        if (strcmp(words[i], name) == 0) {
            return 1;
        }
    }
    return 0;
}

static Node *new_node(Compiler *c, int kind, int line) {
    Node *n = allocate(c, sizeof(Node));
    n->kind = kind;
    n->line = line;
    return n;
}

static Block *parse_block(Compiler *c);
static Node *parse_expression(Compiler *c, int limit);

static void add_item(Compiler *c, Node *n, Node *item, int *capacity) {
    if (n->count == *capacity) {
        *capacity = *capacity ? *capacity * 2 : 8;
        Node **items = allocate(c, (size_t)*capacity * sizeof(Node *));
        if (n->count) {
            memcpy(items, n->items, (size_t)n->count * sizeof(Node *));
        }
        n->items = items;
    }
    n->items[n->count++] = item;
}

/* A table constructor, its "{" already read: {a, b, c} (a command's repeated group, or the
 * words of rpn{...}). */
static Node *parse_table(Compiler *c, int line) {
    Node *table = new_node(c, N_TABLE, line);
    int capacity = 0;
    while (!is_symbol(peek(c), "}")) {
        Node *item = parse_expression(c, 0);
        if (item == NULL) {
            return NULL;
        }
        add_item(c, table, item, &capacity);
        if (!accept(c, ",") && !accept(c, ";")) {
            break;
        }
    }
    return expect(c, "}") ? table : NULL;
}

/* Arguments after the callee: (a, b) or {a, b}. */
static int parse_arguments(Compiler *c, Node *call) {
    int capacity = 0;
    if (is_symbol(peek(c), "{")) {
        Node *table = parse_table(c, next(c)->line);
        if (table == NULL) {
            return 0;
        }
        add_item(c, call, table, &capacity);
        return 1;
    }
    if (!expect(c, "(")) {
        return 0;
    }
    if (accept(c, ")")) {
        return 1;
    }
    for (;;) {
        Node *arg;
        if (is_word(peek(c), "function")) {
            int line = next(c)->line;
            if (!expect(c, "(") || !expect(c, ")")) {
                return 0;
            }
            arg = new_node(c, N_FUNCTION, line);
            arg->body = parse_block(c);
            if (arg->body == NULL || !expect_word(c, "end")) {
                return 0;
            }
        } else {
            arg = parse_expression(c, 0);
            if (arg == NULL) {
                return 0;
            }
        }
        add_item(c, call, arg, &capacity);
        if (!accept(c, ",")) {
            break;
        }
    }
    return expect(c, ")");
}

static Node *parse_primary(Compiler *c) {
    Token *t = peek(c);
    if (t->kind == T_NUMBER) {
        next(c);
        Node *n = new_node(c, N_NUMBER, t->line);
        n->number = t->number;
        n->integer = t->integer;
        return n;
    }
    if (is_symbol(t, "-") && peek_at(c, 1)->kind == T_NUMBER) {
        next(c);
        Token *number = next(c);
        Node *n = new_node(c, N_NUMBER, t->line);
        n->number = -number->number;
        n->integer = number->integer;
        return n;
    }
    if (is_symbol(t, "{")) {
        next(c);
        return parse_table(c, t->line);
    }
    if (is_symbol(t, "(")) {
        next(c);
        Node *n = parse_expression(c, 0);
        if (n == NULL || !expect(c, ")")) {
            return NULL;
        }
        n->paren = 1;
        return n;
    }
    if (t->kind == T_NAME && !keyword(t->text)) {
        next(c);
        if (accept(c, ".")) {
            const char *field = expect_name(c);
            if (field == NULL) {
                return NULL;
            }
            if (is_symbol(peek(c), "(") || is_symbol(peek(c), "{")) {
                if (strcmp(t->text, "go") != 0) {
                    fail(c, t->line, "%s.%s(...): only go.<command>(...) calls a field of a table", t->text, field);
                    return NULL;
                }
                Node *n = new_node(c, N_CALL, t->line);
                n->name = field;
                n->go = 1;
                return parse_arguments(c, n) ? n : NULL;
            }
            Node *n = new_node(c, N_FIELD, t->line);
            n->name = t->text;
            n->field = field;
            return n;
        }
        if (is_symbol(peek(c), "(") || is_symbol(peek(c), "{")) {
            Node *n = new_node(c, N_CALL, t->line);
            n->name = t->text;
            return parse_arguments(c, n) ? n : NULL;
        }
        Node *n = new_node(c, N_NAME, t->line);
        n->name = t->text;
        return n;
    }
    fail(c, t->line, "an expression expected near %s", describe(t));
    return NULL;
}

/* Lua's binary operators the language uses: their precedence and token. */
typedef struct Operator {
    const char *symbol;
    int precedence;
    int token;
} Operator;

static const Operator operators[] = {
    {"or", 1, 9},  {"and", 2, 8}, {"<", 3, 0},  {"<=", 3, 1}, {">", 3, 2},  {">=", 3, 3},  {"==", 3, 4},
    {"~=", 3, 5},  {"|", 4, 17},  {"&", 6, 16}, {"+", 9, 21}, {"-", 9, 22}, {"*", 10, 18}, {"/", 10, 19},
    {"%", 10, 20}, {NULL, 0, 0}};

static const Operator *binary_operator(const Token *t) {
    for (int i = 0; operators[i].symbol != NULL; i++) {
        if ((t->kind == T_SYMBOL && strcmp(t->symbol, operators[i].symbol) == 0) ||
            (t->kind == T_NAME && strcmp(t->text, operators[i].symbol) == 0)) {
            return &operators[i];
        }
    }
    return NULL;
}

static Node *parse_expression(Compiler *c, int limit) {
    if (is_word(peek(c), "not")) {
        fail(c, peek(c)->line, "'not' is only written as `if not (E) then goto L end`; write E == 0");
        return NULL;
    }
    Node *left = parse_primary(c);
    while (left != NULL) {
        const Operator *op = binary_operator(peek(c));
        if (op == NULL || op->precedence <= limit) {
            break;
        }
        int line = next(c)->line;
        Node *right = parse_expression(c, op->precedence);
        if (right == NULL) {
            return NULL;
        }
        Node *n = new_node(c, N_BINARY, line);
        n->op = op->token;
        n->left = left;
        n->right = right;
        left = n;
    }
    return left;
}

static void add_statement(Compiler *c, Block *b, Stmt *s) {
    if (b->count == b->capacity) {
        b->capacity = b->capacity ? b->capacity * 2 : 16;
        Stmt **items = allocate(c, (size_t)b->capacity * sizeof(Stmt *));
        if (b->count) {
            memcpy(items, b->items, (size_t)b->count * sizeof(Stmt *));
        }
        b->items = items;
    }
    b->items[b->count++] = s;
}

static Stmt *new_statement(Compiler *c, int kind, int line) {
    Stmt *s = allocate(c, sizeof(Stmt));
    s->kind = kind;
    s->line = line;
    return s;
}

static int block_end(const Token *t) {
    return t->kind == T_EOF || is_word(t, "end") || is_word(t, "else") || is_word(t, "elseif");
}

static Stmt *parse_if(Compiler *c, int line);

static Stmt *parse_statement(Compiler *c) {
    Token *t = peek(c);
    int line = t->line;
    if (accept(c, ";")) {
        return new_statement(c, S_LABEL, line); /* an empty statement: a label with no name */
    }
    if (accept(c, "::")) {
        Stmt *s = new_statement(c, S_LABEL, line);
        s->name = expect_name(c);
        return s->name != NULL && expect(c, "::") ? s : NULL;
    }
    if (accept_word(c, "goto")) {
        Stmt *s = new_statement(c, S_GOTO, line);
        s->name = expect_name(c);
        return s->name != NULL ? s : NULL;
    }
    if (accept_word(c, "break")) {
        return new_statement(c, S_BREAK, line);
    }
    if (accept_word(c, "return")) {
        if (!block_end(peek(c))) {
            fail(c, line, "return must end its block (write `do return end` in the middle of one)");
            return NULL;
        }
        return new_statement(c, S_RETURN, line);
    }
    if (accept_word(c, "do")) {
        if (!expect_word(c, "return") || !expect_word(c, "end")) {
            return NULL;
        }
        return new_statement(c, S_RETURN, line);
    }
    if (accept_word(c, "if")) {
        return parse_if(c, line);
    }
    if (accept_word(c, "while")) {
        Stmt *s = new_statement(c, S_WHILE, line);
        s->expr = parse_expression(c, 0);
        if (s->expr == NULL || !expect_word(c, "do")) {
            return NULL;
        }
        s->then = parse_block(c);
        return s->then != NULL && expect_word(c, "end") ? s : NULL;
    }
    Node *e = parse_primary(c);
    if (e == NULL) {
        return NULL;
    }
    if (accept(c, "=")) {
        if (e->kind != N_FIELD) {
            fail(c, line, "only var.x, byte.x and tbl.x can be assigned");
            return NULL;
        }
        Stmt *s = new_statement(c, S_ASSIGN, line);
        s->target = e;
        s->expr = parse_expression(c, 0);
        return s->expr != NULL ? s : NULL;
    }
    if (e->kind != N_CALL) {
        fail(c, line, "a statement expected (a command, an assignment or control flow)");
        return NULL;
    }
    Stmt *s = new_statement(c, S_CALL, line);
    s->expr = e;
    return s;
}

static Stmt *parse_if(Compiler *c, int line) {
    if (accept_word(c, "not")) {
        Stmt *s = new_statement(c, S_IFNOT, line);
        if (!expect(c, "(")) {
            return NULL;
        }
        s->expr = parse_expression(c, 0);
        if (s->expr == NULL || !expect(c, ")") || !expect_word(c, "then")) {
            return NULL;
        }
        if (accept_word(c, "goto")) {
            Node *n = new_node(c, N_NAME, peek(c)->line);
            n->name = expect_name(c);
            if (n->name == NULL) {
                return NULL;
            }
            s->target = n;
        } else {
            Node *n = parse_primary(c);
            if (n == NULL) {
                return NULL;
            }
            if (n->kind != N_CALL || n->go || (strcmp(n->name, "jump") != 0 && strcmp(n->name, "jump_word") != 0)) {
                fail(c, line, "`if not (E) then` takes one goto L, jump(F) or jump_word(n)");
                return NULL;
            }
            s->target = n;
        }
        return expect_word(c, "end") ? s : NULL;
    }
    Stmt *s = new_statement(c, S_IF, line);
    s->expr = parse_expression(c, 0);
    if (s->expr == NULL || !expect_word(c, "then")) {
        return NULL;
    }
    s->then = parse_block(c);
    if (s->then == NULL) {
        return NULL;
    }
    int elseif_line = peek(c)->line;
    if (accept_word(c, "elseif")) {
        s->orelse = allocate(c, sizeof(Block));
        Stmt *inner = parse_if(c, elseif_line);
        if (inner == NULL) {
            return NULL;
        }
        add_statement(c, s->orelse, inner);
        return s; /* the inner if took the `end` */
    }
    if (accept_word(c, "else")) {
        s->orelse = parse_block(c);
        if (s->orelse == NULL) {
            return NULL;
        }
    }
    return expect_word(c, "end") ? s : NULL;
}

static Block *parse_block(Compiler *c) {
    Block *b = allocate(c, sizeof(Block));
    while (!block_end(peek(c)) && !c->failed) {
        Stmt *s = parse_statement(c);
        if (s == NULL) {
            return NULL;
        }
        if (s->kind == S_LABEL && s->name == NULL) {
            continue;
        }
        add_statement(c, b, s);
    }
    return c->failed ? NULL : b;
}

static int parse_chunk(Compiler *c) {
    while (peek(c)->kind != T_EOF && !c->failed) {
        Token *t = peek(c);
        int local = 0;
        if (accept(c, ";")) {
            continue;
        }
        if (is_word(t, "local") && is_word(peek_at(c, 1), "function")) {
            next(c);
            local = 1;
            t = peek(c);
        }
        if (accept_word(c, "function")) {
            Function f = {0};
            f.line = t->line;
            f.local = local;
            f.name = expect_name(c);
            if (f.name == NULL || !expect(c, "(") || !expect(c, ")")) {
                return 0;
            }
            f.body = parse_block(c);
            if (f.body == NULL || !expect_word(c, "end")) {
                return 0;
            }
            size_t capacity = (size_t)c->function_capacity;
            c->functions = grow_array(c->functions, &capacity, (size_t)c->function_count + 1, sizeof(Function));
            c->function_capacity = (int)capacity;
            c->functions[c->function_count++] = f;
            continue;
        }
        if (is_word(t, "local")) {
            /* local text = require "text/..." */
            next(c);
            if (expect_name(c) == NULL || !expect(c, "=") || !expect_word(c, "require")) {
                return 0;
            }
            if (peek(c)->kind == T_STRING) {
                next(c);
            } else if (!expect(c, "(") || next(c)->kind != T_STRING || !expect(c, ")")) {
                if (!c->failed) {
                    fail(c, t->line, "require takes a string");
                }
                return 0;
            }
            continue;
        }
        if (is_word(t, "date")) {
            next(c);
            if (!expect(c, "(")) {
                return 0;
            }
            for (int i = 0; i < 4; i++) {
                Token *n = next(c);
                if (n->kind != T_NUMBER || !n->integer || n->number < 0 || n->number > 65535 ||
                    (i < 3 && !expect(c, ","))) {
                    if (!c->failed) {
                        fail(c, n->line, "date takes four numbers");
                    }
                    return 0;
                }
                c->date[i] = (uint16_t)n->number;
            }
            if (!expect(c, ")")) {
                return 0;
            }
            continue;
        }
        if (is_word(t, "entry_names")) {
            next(c);
            if (!expect(c, "{")) {
                return 0;
            }
            while (!accept(c, "}")) {
                const char *from = expect_name(c);
                if (from == NULL || !expect(c, "=")) {
                    return 0;
                }
                Token *to = next(c);
                if (to->kind != T_STRING || to->length == 0 || to->length > 16 || memchr(to->text, 0, to->length)) {
                    fail(c, to->line, "an entry's name is a string of 1 to 16 characters");
                    return 0;
                }
                if (c->rename_count == 512) {
                    fail(c, to->line, "too many entry names");
                    return 0;
                }
                snprintf(c->renames_from[c->rename_count], MAX_NAME, "%s", from);
                memcpy(c->renames_to[c->rename_count], to->text, to->length);
                c->renames_to[c->rename_count][to->length] = 0;
                c->rename_count++;
                if (!accept(c, ",") && !accept(c, ";")) {
                    if (!expect(c, "}")) {
                        return 0;
                    }
                    break;
                }
            }
            continue;
        }
        fail(c, t->line, "a function, date(...) or entry_names{...} expected near %s", describe(t));
        return 0;
    }
    return !c->failed;
}

/* --------------------------------------------------------------------------- */
/* Code generation */

static int new_label(Compiler *c) {
    c->labels = grow_array(c->labels, &c->label_capacity, (size_t)c->label_count + 1, sizeof(int32_t));
    c->labels[c->label_count] = -1;
    return c->label_count++;
}

static void place(Compiler *c, int label) {
    c->labels[label] = (int32_t)c->body.length;
}

static uint32_t here(const Compiler *c) {
    return (uint32_t)c->body.length;
}

static void put(Compiler *c, uint32_t word) {
    uint8_t b[4] = {(uint8_t)(word >> 24), (uint8_t)(word >> 16), (uint8_t)(word >> 8), (uint8_t)word};
    fs_buffer_add(&c->body, b, 4);
}

static void put_fixup(Compiler *c, int label, int kind, int line) {
    c->fixups = grow_array(c->fixups, &c->fixup_capacity, c->fixup_count + 1, sizeof(Fixup));
    Fixup *f = &c->fixups[c->fixup_count++];
    f->at = here(c);
    f->label = label;
    f->kind = kind;
    f->line = line;
    put(c, 0);
}

static const Named *find_named(const Compiler *c, const char *name, int function) {
    for (int i = 0; i < c->name_count; i++) {
        if (c->names[i].function == function && strcmp(c->names[i].name, name) == 0) {
            return &c->names[i];
        }
    }
    return NULL;
}

static int add_named(Compiler *c, const char *name, int function, int line) {
    if (find_named(c, name, function) != NULL) {
        fail(c, line, function < 0 ? "function %s is defined twice" : "label %s is defined twice", name);
        return -1;
    }
    c->names = grow_array(c->names, &c->name_capacity, (size_t)c->name_count + 1, sizeof(Named));
    Named *n = &c->names[c->name_count++];
    n->name = name;
    n->function = function;
    n->label = new_label(c);
    return n->label;
}

static int opcode_named(const Compiler *c, const char *name) {
    for (int op = 0; op < FS_OPCODES; op++) {
        if (c->table->op[op].name != NULL && c->table->op[op].special == FS_SPECIAL_NONE &&
            strcmp(c->table->op[op].name, name) == 0) {
            return op;
        }
    }
    return -1;
}

static void put_opcode(Compiler *c, int opcode, int marker) {
    if (marker) {
        put(c, 0xD);
    }
    put(c, (uint32_t)opcode);
}

static uint32_t float_bits(double value) {
    float f = (float)value;
    uint32_t bits;
    memcpy(&bits, &f, 4);
    return bits;
}

typedef struct Words {
    uint32_t w[512];
    int count;
} Words;

static int add_word(Compiler *c, Words *w, uint32_t word, int line) {
    if (w->count == (int)(sizeof(w->w) / sizeof(w->w[0]))) {
        fail(c, line, "expression too long");
        return 0;
    }
    w->w[w->count++] = word;
    return 1;
}

static int integer_value(Compiler *c, const Node *n, long long low, long long high, long long *out) {
    if (n->kind != N_NUMBER || !n->integer || n->number < (double)low || n->number > (double)high) {
        fail(c, n->line, "a whole number from %lld to %lld expected", low, high);
        return 0;
    }
    *out = (long long)n->number;
    return 1;
}

static int digits_after(const char *text, const char *prefix, int base, long long high, long long *out) {
    size_t n = strlen(prefix);
    if (strncmp(text, prefix, n) != 0 || text[n] == 0) {
        return 0;
    }
    char *stop;
    long long value = strtoll(text + n, &stop, base);
    if (*stop != 0 || value < 0 || value > high) {
        return 0;
    }
    *out = value;
    return 1;
}

static const char *const variable_names[] = {"gold", "title_points", "hp_vyse", "hp_aika", "hp_fina",
                                             "hp_drachma", "hp_enrique", "hp_gilder", NULL, "answer"};
static const char *const party_names[] = {"vyse", "aika", "fina", "drachma", "enrique", "gilder"};

/* A var/byte/tbl field as its token, or 0. */
static uint32_t storage_token(Compiler *c, const Node *n, int quiet) {
    long long index;
    if (strcmp(n->name, "var") == 0) {
        for (int i = 0; i < 10; i++) {
            if (variable_names[i] != NULL && strcmp(variable_names[i], n->field) == 0) {
                return 0x50000000u | (uint32_t)i;
            }
        }
        if (digits_after(n->field, "v", 10, 0xFFFFFF, &index)) {
            return 0x50000000u | (uint32_t)index;
        }
    } else if (strcmp(n->name, "byte") == 0) {
        if (digits_after(n->field, "b", 10, 0xFFFFFF, &index)) {
            return 0x10000000u | (uint32_t)index;
        }
    } else if (strcmp(n->name, "tbl") == 0) {
        if (digits_after(n->field, "t", 10, 0xFFFFFF, &index)) {
            return 0x40000000u | (uint32_t)index;
        }
    } else {
        if (!quiet) {
            fail(c, n->line, "%s.%s is not a variable (var.x, byte.bN or tbl.tN)", n->name, n->field);
        }
        return 0;
    }
    if (!quiet) {
        fail(c, n->line, "%s.%s does not name one", n->name, n->field);
    }
    return 0;
}

/* A number a constant stands for (flags.fN, party.x, obj.oN), or -1 with an error. */
static long long constant_number(Compiler *c, const Node *n) {
    long long value;
    if (strcmp(n->name, "flags") == 0 && digits_after(n->field, "f", 16, 0xFFFFFF, &value)) {
        return value;
    }
    if (strcmp(n->name, "obj") == 0 && digits_after(n->field, "o", 10, 0xFFFFFF, &value)) {
        return value;
    }
    if (strcmp(n->name, "party") == 0) {
        for (int i = 0; i < 6; i++) {
            if (strcmp(party_names[i], n->field) == 0) {
                return 30000 + i;
            }
        }
    }
    fail(c, n->line, "%s.%s is not a constant", n->name, n->field);
    return -1;
}

static int binary_token(const char *name) {
    static const char *const names[] = {"op_and", "op_or", "op_mul", "op_div", "op_mod", "op_add", "op_sub", "assign"};
    static const int tokens[] = {6, 7, 11, 12, 13, 14, 15, 10};
    for (int i = 0; i < 8; i++) {
        if (strcmp(names[i], name) == 0) {
            return tokens[i];
        }
    }
    return -1;
}

static int emit_expression(Compiler *c, const Node *n, Words *w) {
    switch (n->kind) {
    case N_NUMBER:
        return add_word(c, w, 0x04000000u, n->line) && add_word(c, w, float_bits(n->number), n->line);
    case N_BINARY:
        return emit_expression(c, n->left, w) && emit_expression(c, n->right, w) &&
               add_word(c, w, (uint32_t)n->op, n->line);
    case N_FIELD: {
        if (strcmp(n->name, "var") == 0 || strcmp(n->name, "byte") == 0 || strcmp(n->name, "tbl") == 0) {
            uint32_t token = storage_token(c, n, 0);
            return token != 0 && add_word(c, w, token, n->line);
        }
        long long value = constant_number(c, n);
        return value >= 0 && add_word(c, w, 0x04000000u, n->line) &&
               add_word(c, w, float_bits((double)value), n->line);
    }
    case N_CALL: {
        if (n->go) {
            break;
        }
        int token = binary_token(n->name);
        if (token >= 0) {
            if (n->count != 2) {
                fail(c, n->line, "%s takes two values", n->name);
                return 0;
            }
            return emit_expression(c, n->items[0], w) && emit_expression(c, n->items[1], w) &&
                   add_word(c, w, (uint32_t)token, n->line);
        }
        if (strcmp(n->name, "flag") == 0) {
            long long value;
            if (n->count != 1 || n->items[0]->kind != N_FIELD || strcmp(n->items[0]->name, "flags") != 0 ||
                !digits_after(n->items[0]->field, "f", 16, 0xFFFFFF, &value)) {
                fail(c, n->line, "flag takes one flags.fN");
                return 0;
            }
            return add_word(c, w, 0x20000000u | (uint32_t)value, n->line);
        }
        if (strcmp(n->name, "imm") == 0) {
            long long whole, fraction = 0;
            if (n->count < 1 || n->count > 2 || !integer_value(c, n->items[0], -32768, 32767, &whole) ||
                (n->count == 2 && !integer_value(c, n->items[1], 0, 255, &fraction))) {
                if (!c->failed) {
                    fail(c, n->line, "imm takes a whole number and a fraction byte");
                }
                return 0;
            }
            return add_word(c, w, 0x08000000u | ((uint32_t)whole & 0xFFFFu) << 8 | (uint32_t)fraction, n->line);
        }
        if (strcmp(n->name, "num") == 0) {
            if (n->count != 1 || n->items[0]->kind != N_NUMBER) {
                fail(c, n->line, "num takes a number");
                return 0;
            }
            return emit_expression(c, n->items[0], w);
        }
        if (strcmp(n->name, "float_bits") == 0) {
            long long bits;
            if (n->count != 1 || !integer_value(c, n->items[0], 0, 0xFFFFFFFFLL, &bits)) {
                return 0;
            }
            return add_word(c, w, 0x04000000u, n->line) && add_word(c, w, (uint32_t)bits, n->line);
        }
        break;
    }
    default:
        break;
    }
    fail(c, n->line, "%s cannot be used in an expression here", n->kind == N_NAME || n->kind == N_CALL ? n->name : "this");
    return 0;
}

static const char *const sentinel_names[] = {"none", "ground", "unset", "unset2"};
static const uint32_t sentinel_words[] = {0x7F7FFFFFu, 0x00800000u, 0x7FFFFFFFu, 0x7FFFFFFEu};

/* A whole operand: its words with the 0x1D, or a sentinel's one word. type: the API's
 * letter for it (n, i, o, f). */
static int emit_operand(Compiler *c, const Node *n, char type, Words *w) {
    if (n->kind == N_NAME) {
        for (int i = 0; i < 4; i++) {
            if (strcmp(n->name, sentinel_names[i]) == 0) {
                return add_word(c, w, sentinel_words[i], n->line);
            }
        }
    }
    if (n->kind == N_CALL && !n->go && strcmp(n->name, "rpn") == 0) {
        if (n->count != 1 || n->items[0]->kind != N_TABLE) {
            fail(c, n->line, "rpn takes {words}");
            return 0;
        }
        const Node *table = n->items[0];
        for (int i = 0; i < table->count; i++) {
            long long word;
            if (!integer_value(c, table->items[i], 0, 0xFFFFFFFFLL, &word) || !add_word(c, w, (uint32_t)word, n->line)) {
                return 0;
            }
        }
        return add_word(c, w, 0x1D, n->line);
    }
    if (type == 'i' && n->kind == N_NUMBER && n->integer && !n->paren) {
        long long whole;
        if (!integer_value(c, n, -32768, 32767, &whole)) {
            return 0;
        }
        return add_word(c, w, 0x08000000u | ((uint32_t)whole & 0xFFFFu) << 8, n->line) && add_word(c, w, 0x1D, n->line);
    }
    return emit_expression(c, n, w) && add_word(c, w, 0x1D, n->line);
}

static void put_words(Compiler *c, const Words *w) {
    for (int i = 0; i < w->count; i++) {
        put(c, w->w[i]);
    }
}

/* A jump target written as a name: a label of the current function, or a function. */
static int target_label(Compiler *c, const char *name, int line) {
    const Named *n = find_named(c, name, c->current);
    if (n == NULL) {
        n = find_named(c, name, -1);
    }
    if (n == NULL) {
        fail(c, line, "%s is neither a label of this function nor a function", name);
        return -1;
    }
    return n->label;
}

static int function_label(Compiler *c, const Node *n) {
    if (n->kind != N_NAME) {
        fail(c, n->line, "a function's name expected");
        return -1;
    }
    const Named *f = find_named(c, n->name, -1);
    if (f == NULL) {
        fail(c, n->line, "%s is not a function of this file", n->name);
        return -1;
    }
    return f->label;
}

static int message_index(Compiler *c, const Node *n, int inline_text) {
    if (n->kind != N_FIELD || strcmp(n->name, "text") != 0) {
        fail(c, n->line, inline_text ? "a string constant (files.x or text.x) expected" : "a message (text.x) expected");
        return -1;
    }
    for (size_t i = 0; i < c->messages->count; i++) {
        if (strcmp(c->messages->items[i].key, n->field) == 0) {
            if (!inline_text && c->messages->items[i].inline_text) {
                fail(c, n->line, "text.%s is inline text, not a message", n->field);
                return -1;
            }
            return (int)i;
        }
    }
    fail(c, n->line, "text.%s is not in the script's text table", n->field);
    return -1;
}

static int pool_label(Compiler *c, const char *text, size_t length) {
    for (size_t i = 0; i < c->pool_count; i++) {
        if (c->pool_length[i] == length && memcmp(c->pool_text[i], text, length) == 0) {
            return c->pool_label[i];
        }
    }
    size_t capacity = c->pool_capacity;
    c->pool_text = grow_array(c->pool_text, &capacity, c->pool_count + 1, sizeof(char *));
    capacity = c->pool_capacity;
    c->pool_length = grow_array(c->pool_length, &capacity, c->pool_count + 1, sizeof(size_t));
    capacity = c->pool_capacity;
    c->pool_label = grow_array(c->pool_label, &capacity, c->pool_count + 1, sizeof(int));
    c->pool_capacity = capacity;
    char *copy = allocate(c, length + 1);
    memcpy(copy, text, length);
    c->pool_text[c->pool_count] = copy;
    c->pool_length[c->pool_count] = length;
    c->pool_label[c->pool_count] = new_label(c);
    return c->pool_label[c->pool_count++];
}

/* An S or T operand: files.x or text.x (inline text). */
static int string_operand(Compiler *c, const Node *n) {
    if (n->kind == N_FIELD && strcmp(n->name, "files") == 0) {
        const char *value = c->strings != NULL ? fs_strings_value(c->strings, n->field) : NULL;
        if (value == NULL) {
            fail(c, n->line, "files.%s is not a known name", n->field);
            return 0;
        }
        put_fixup(c, pool_label(c, value, strlen(value)), 'S', n->line);
        return 1;
    }
    int index = message_index(c, n, 1);
    if (index < 0) {
        return 0;
    }
    const FsMessage *m = &c->messages->items[index];
    if (!m->inline_text) {
        fail(c, n->line, "text.%s is a message, not inline text", n->field);
        return 0;
    }
    put_fixup(c, pool_label(c, (const char *)m->text, m->length), 'S', n->line);
    return 1;
}

static int letters_in(const char *from, const char *to) {
    int n = 0;
    for (const char *p = from; p < to; p++) {
        n += strchr("XSTRWJ", *p) != NULL;
    }
    return n;
}

static int emit_layout(Compiler *c, const Node *call, const char *name, const char *layout, const char *types,
                       int *ai, int line);

/* A repeated group's table: {a, b, c} when the group is one operand, otherwise a table of
 * rows, {{a, b}, {c, d}}. The count word before it is the number of items. */
static int emit_group(Compiler *c, const Node *table, const char *name, const char *group, const char *types,
                      int size, int line) {
    for (int k = 0; k < table->count; k++) {
        const Node *row = table;
        int ri = k;
        if (size > 1) {
            row = table->items[k];
            ri = 0;
            if (row->kind != N_TABLE || row->count != size) {
                fail(c, row->line, "each row of %s's table holds %d values", name, size);
                return 0;
            }
        }
        if (!emit_layout(c, row, name, group, types, &ri, line)) {
            return 0;
        }
    }
    return 1;
}

/* The table argument of a repeated group, at args[index]. */
static const Node *group_table(Compiler *c, const Node *call, const char *name, int index, int size, int line) {
    if (index >= call->count || call->items[index]->kind != N_TABLE) {
        fail(c, line, "%s takes %d argument%s, then a table of %s", name, index, index == 1 ? "" : "s",
             size == 1 ? "values" : "rows");
        return NULL;
    }
    return call->items[index];
}

/* Emits operands for `layout` (types in step) from args[*ai...]; stops at ')' or the end. */
static int emit_layout(Compiler *c, const Node *call, const char *name, const char *layout, const char *types,
                       int *ai, int line) {
    const char *p = layout;
    while (*p != 0 && *p != ')') {
        char kind = *p;
        char type = types[p - layout];
        if (kind == 'N' || kind == 'C') {
            /* A repeated group, written as a table: its count is the table's length. C's
             * group is the P(...) further on, after the letters between them. */
            const char *open = strchr(p, '(');
            const char *close = open != NULL ? strchr(open, ')') : NULL;
            if (open == NULL || close == NULL) {
                fail(c, line, "malformed layout %s", layout);
                return 0;
            }
            int between = kind == 'C' ? letters_in(p + 1, open - 1) : 0;
            int size = letters_in(open + 1, close);
            const Node *table = group_table(c, call, name, *ai + between, size, line);
            if (table == NULL || size == 0) {
                return 0;
            }
            put(c, (uint32_t)table->count);
            if (kind == 'C') {
                p++;
                continue;
            }
            (*ai)++;
            if (!emit_group(c, table, name, open + 1, types + (open + 1 - layout), size, line)) {
                return 0;
            }
            p = close + 1;
            continue;
        }
        if (kind == 'P') {
            const char *close = strchr(p, ')');
            int size = letters_in(p + 2, close);
            const Node *table = group_table(c, call, name, (*ai)++, size, line);
            if (table == NULL || !emit_group(c, table, name, p + 2, types + (p + 2 - layout), size, line)) {
                return 0;
            }
            p = close + 1;
            continue;
        }
        if (strchr("XSTRWJ", kind) == NULL) {
            p++;
            continue;
        }
        if (*ai >= call->count) {
            fail(c, line, "%s takes more arguments", name);
            return 0;
        }
        const Node *arg = call->items[(*ai)++];
        if (kind == 'X') {
            Words w = {{0}, 0};
            if (!emit_operand(c, arg, type, &w)) {
                return 0;
            }
            put_words(c, &w);
        } else if (kind == 'W') {
            long long value;
            if (arg->kind == N_NAME && strcmp(arg->name, "default") == 0) {
                put(c, 0xFFFFFFFFu);
            } else if (integer_value(c, arg, 0, 0xFFFFFFFFLL, &value)) {
                put(c, (uint32_t)value);
            } else {
                return 0;
            }
        } else if (kind == 'J') {
            if (arg->kind != N_NAME) {
                fail(c, arg->line, "a label or function name expected");
                return 0;
            }
            int label = target_label(c, arg->name, arg->line);
            if (label < 0) {
                return 0;
            }
            put_fixup(c, label, 'J', arg->line);
        } else if (kind == 'R') {
            int index = message_index(c, arg, 0);
            if (index < 0) {
                return 0;
            }
            put_fixup(c, c->message_labels[index], 'J', arg->line);
        } else if (!string_operand(c, arg)) {
            return 0;
        }
        p++;
    }
    return 1;
}

static int emit_statement(Compiler *c, const Stmt *s, int last);

/* A command (or a call of a function of this file) written as a call. */
static int emit_command(Compiler *c, const Node *call, int line, int in_payload) {
    const char *name = call->name;
    if (!call->go && find_named(c, name, -1) != NULL) {
        if (call->count != 0) {
            fail(c, line, "a call of %s takes no arguments", name);
            return 0;
        }
        put_opcode(c, c->opcode_of[FS_SPECIAL_CALL], 0);
        put_fixup(c, find_named(c, name, -1)->label, 'J', line);
        c->falls = 1;
        return 1;
    }
    if (call->go && strcmp(name, "call") == 0) {
        if (call->count != 1) {
            fail(c, line, "go.call takes a function");
            return 0;
        }
        int label = function_label(c, call->items[0]);
        if (label < 0) {
            return 0;
        }
        put_opcode(c, c->opcode_of[FS_SPECIAL_CALL], 1);
        put_fixup(c, label, 'J', line);
        c->falls = 1;
        return 1;
    }
    if (strcmp(name, "later") == 0) {
        if (in_payload || call->count != 2 || call->items[1]->kind != N_FUNCTION ||
            call->items[1]->body->count != 1) {
            fail(c, line, "later takes ticks and function() <one command> end");
            return 0;
        }
        Words w = {{0}, 0};
        if (!emit_operand(c, call->items[0], 'n', &w)) {
            return 0;
        }
        put_opcode(c, c->opcode_of[FS_SPECIAL_LATER], call->go);
        put_words(c, &w);
        uint32_t size_at = here(c);
        put(c, 0);
        uint32_t start = here(c);
        const Stmt *inner = call->items[1]->body->items[0];
        if (inner->kind != S_CALL && inner->kind != S_ASSIGN) {
            fail(c, inner->line, "later runs one command or assignment");
            return 0;
        }
        if (inner->kind == S_CALL && (inner->expr->go || find_named(c, inner->expr->name, -1) != NULL)) {
            fail(c, inner->line, "later runs one command, not a chained one or a call");
            return 0;
        }
        if (inner->kind == S_CALL) {
            if (!emit_command(c, inner->expr, inner->line, 1)) {
                return 0;
            }
        } else if (!emit_statement(c, inner, 0)) {
            return 0;
        }
        uint32_t size = here(c) - start; /* the handler steps over the size word and this many bytes */
        c->body.data[size_at] = (char)(size >> 24);
        c->body.data[size_at + 1] = (char)(size >> 16);
        c->body.data[size_at + 2] = (char)(size >> 8);
        c->body.data[size_at + 3] = (char)size;
        c->falls = 1;
        return 1;
    }
    if (strcmp(name, "available") == 0 && !call->go) {
        if (call->count > 1) {
            fail(c, line, "available takes one condition, or none");
            return 0;
        }
        put(c, (uint32_t)c->opcode_of[FS_SPECIAL_FRAME]);
        if (call->count == 1) {
            Words w = {{0}, 0};
            if (!emit_operand(c, call->items[0], 'n', &w)) {
                return 0;
            }
            if (w.count > 1 && w.w[w.count - 1] == 0x1D) {
                w.count--;
            }
            put_words(c, &w);
        }
        put(c, 0x1D);
        c->falls = 1;
        return 1;
    }
    if (strcmp(name, "switch") == 0 && !call->go) {
        if (call->count < 1 || call->count % 2 != 1) {
            fail(c, line, "switch takes a key, then tag and target pairs");
            return 0;
        }
        Words w = {{0}, 0};
        if (!emit_operand(c, call->items[0], 'n', &w)) {
            return 0;
        }
        put_opcode(c, c->opcode_of[FS_SPECIAL_SWITCH], 0);
        put_words(c, &w);
        int ai = 1;
        put(c, (uint32_t)(call->count - 1) / 2);
        for (int i = 0; i < (call->count - 1) / 2; i++) {
            if (!emit_layout(c, call, "switch", "WJ", "..", &ai, line)) {
                return 0;
            }
        }
        c->falls = 1;
        return 1;
    }
    if ((strcmp(name, "jump") == 0 || strcmp(name, "jump_word") == 0) && !call->go) {
        put_opcode(c, c->opcode_of[FS_SPECIAL_GOTO], 0);
        if (call->count != 1) {
            fail(c, line, "%s takes one argument", name);
            return 0;
        }
        if (name[4] == '_') {
            long long word;
            if (!integer_value(c, call->items[0], 0, 0xFFFFFFFFLL, &word)) {
                return 0;
            }
            put(c, (uint32_t)word);
        } else {
            int label = function_label(c, call->items[0]);
            if (label < 0) {
                return 0;
            }
            put_fixup(c, label, 'G', line);
        }
        c->falls = 0;
        return 1;
    }
    if (strcmp(name, "set_var") == 0 || strcmp(name, "set_byte") == 0 || strcmp(name, "set_table") == 0) {
        int special = name[4] == 'v' ? FS_SPECIAL_SET_VAR : name[4] == 'b' ? FS_SPECIAL_SET_BYTE : FS_SPECIAL_SET_TABLE;
        Words w = {{0}, 0};
        if (call->count != 1 || !emit_operand(c, call->items[0], 'n', &w)) {
            if (!c->failed) {
                fail(c, line, "%s takes one expression", name);
            }
            return 0;
        }
        put_opcode(c, c->opcode_of[special], call->go);
        put_words(c, &w);
        c->falls = 1;
        return 1;
    }
    int opcode = opcode_named(c, name);
    if (opcode < 0) {
        fail(c, line, "%s is not a command or a function of this file", name);
        return 0;
    }
    const FsOp *op = &c->table->op[opcode];
    const char *layout = op->layout;
    const char *types = op->types;
    put_opcode(c, opcode, call->go);
    c->falls = 1;
    if (layout[0] == '!') {
        if (call->count != 0) {
            fail(c, line, "%s takes no arguments", name);
            return 0;
        }
        c->falls = 0; /* the handler never moves the cursor on */
        return 1;
    }
    if (strcmp(layout, "#A") == 0) {
        Words w = {{0}, 0};
        if (call->count < 1 || !emit_operand(c, call->items[0], types[0], &w)) {
            if (!c->failed) {
                fail(c, line, "%s takes a value, then a list or `all`", name);
            }
            return 0;
        }
        put_words(c, &w);
        if (call->count == 2 && call->items[1]->kind == N_NAME && strcmp(call->items[1]->name, "all") == 0) {
            put(c, 0x10000);
            c->falls = 0; /* the broadcast path leaves the cursor at the opcode */
            return 1;
        }
        put(c, (uint32_t)(call->count - 1));
        for (int i = 1; i < call->count; i++) {
            Words item = {{0}, 0};
            if (!emit_operand(c, call->items[i], types[1], &item)) {
                return 0;
            }
            put_words(c, &item);
        }
        return 1;
    }
    if (layout[0] == '#') {
        fail(c, line, "%s cannot be written as a call", name);
        return 0;
    }
    int ai = 0;
    if (layout[0] == '@') {
        /* The handler reads its opcode word as the expression's first token. */
        if (call->count < 1) {
            fail(c, line, "%s takes more arguments", name);
            return 0;
        }
        Words w = {{0}, 0};
        if (!emit_operand(c, call->items[0], types[1], &w)) {
            return 0;
        }
        if (w.count == 1 && w.w[0] != 0x1D) {
            fail(c, line, "%s's first argument cannot be none", name);
            return 0;
        }
        put_words(c, &w);
        ai = 1;
        layout += 2;
        types += 2;
    }
    if (!emit_layout(c, call, name, layout, types, &ai, line)) {
        return 0;
    }
    if (ai != call->count) {
        fail(c, line, "%s takes %d argument%s", name, ai, ai == 1 ? "" : "s");
        return 0;
    }
    return 1;
}

static int emit_block(Compiler *c, const Block *b, int last);

static int emit_condition(Compiler *c, const Node *e, int line) {
    Words w = {{0}, 0};
    if (!emit_operand(c, e, 'n', &w)) {
        return 0;
    }
    (void)line;
    put_opcode(c, c->opcode_of[FS_SPECIAL_IF], 0);
    put_words(c, &w);
    return 1;
}

static int emit_statement(Compiler *c, const Stmt *s, int last) {
    switch (s->kind) {
    case S_LABEL: {
        const Named *n = find_named(c, s->name, c->current);
        place(c, n->label);
        c->falls = 1;
        return 1;
    }
    case S_GOTO: {
        int label = target_label(c, s->name, s->line);
        if (label < 0) {
            return 0;
        }
        put_opcode(c, c->opcode_of[FS_SPECIAL_GOTO], 0);
        put_fixup(c, label, 'G', s->line);
        c->falls = 0;
        return 1;
    }
    case S_BREAK:
        if (c->loop_end < 0) {
            fail(c, s->line, "break outside a loop");
            return 0;
        }
        put_opcode(c, c->opcode_of[FS_SPECIAL_GOTO], 0);
        put_fixup(c, c->loop_end, 'G', s->line);
        c->falls = 0;
        return 1;
    case S_RETURN:
        put_opcode(c, c->opcode_of[FS_SPECIAL_RETURN], 0);
        c->falls = 0;
        return 1;
    case S_IFNOT: {
        if (!emit_condition(c, s->expr, s->line)) {
            return 0;
        }
        const Node *t = s->target;
        if (t->kind == N_NAME) {
            int label = target_label(c, t->name, t->line);
            if (label < 0) {
                return 0;
            }
            put_fixup(c, label, 'J', t->line);
        } else if (strcmp(t->name, "jump") == 0) {
            if (t->count != 1) {
                fail(c, t->line, "jump takes a function");
                return 0;
            }
            int label = function_label(c, t->items[0]);
            if (label < 0) {
                return 0;
            }
            put_fixup(c, label, 'J', t->line);
        } else {
            long long word;
            if (t->count != 1 || !integer_value(c, t->items[0], 0, 0xFFFFFFFFLL, &word)) {
                return 0;
            }
            put(c, (uint32_t)word);
        }
        c->falls = 1;
        return 1;
    }
    case S_IF: {
        /* if(E -> else); then; goto end; else: orelse; end: (no else: goto end; end:) */
        if (!emit_condition(c, s->expr, s->line)) {
            return 0;
        }
        int otherwise = new_label(c), end = new_label(c);
        put_fixup(c, otherwise, 'J', s->line);
        if (!emit_block(c, s->then, 0)) {
            return 0;
        }
        put_opcode(c, c->opcode_of[FS_SPECIAL_GOTO], 0);
        put_fixup(c, s->orelse != NULL ? end : otherwise, 'G', s->line);
        place(c, otherwise);
        if (s->orelse != NULL) {
            if (!emit_block(c, s->orelse, 0)) {
                return 0;
            }
            place(c, end);
        }
        c->falls = 1;
        return 1;
    }
    case S_WHILE: {
        /* head: if(E -> end); body; goto head; end: */
        int head = new_label(c), end = new_label(c);
        place(c, head);
        if (!emit_condition(c, s->expr, s->line)) {
            return 0;
        }
        put_fixup(c, end, 'J', s->line);
        int outer = c->loop_end;
        c->loop_end = end;
        int ok = emit_block(c, s->then, 0);
        c->loop_end = outer;
        if (!ok) {
            return 0;
        }
        put_opcode(c, c->opcode_of[FS_SPECIAL_GOTO], 0);
        put_fixup(c, head, 'G', s->line);
        place(c, end);
        c->falls = 1;
        return 1;
    }
    case S_ASSIGN: {
        /* var.x = E: x E =; var.x = var.x + E: x E += (the compound token). */
        const Node *target = s->target;
        uint32_t token = storage_token(c, target, 0);
        if (token == 0) {
            return 0;
        }
        int special = token >> 28 == 5 ? FS_SPECIAL_SET_VAR : token >> 28 == 1 ? FS_SPECIAL_SET_BYTE : FS_SPECIAL_SET_TABLE;
        Words w = {{0}, 0};
        add_word(c, &w, token, s->line);
        const Node *v = s->expr;
        int compound = -1;
        if (v->kind == N_BINARY && !v->paren && v->left->kind == N_FIELD && !v->left->paren &&
            strcmp(v->left->name, target->name) == 0 && strcmp(v->left->field, target->field) == 0) {
            static const int ordinary[] = {16, 17, 18, 19, 20, 21, 22};
            static const int compounds[] = {6, 7, 11, 12, 13, 14, 15};
            for (int i = 0; i < 7; i++) {
                if (v->op == ordinary[i]) {
                    compound = compounds[i];
                }
            }
        }
        if (compound >= 0) {
            if (!emit_expression(c, v->right, &w) || !add_word(c, &w, (uint32_t)compound, s->line)) {
                return 0;
            }
        } else if (!emit_expression(c, v, &w) || !add_word(c, &w, 10, s->line)) {
            return 0;
        }
        add_word(c, &w, 0x1D, s->line);
        put_opcode(c, c->opcode_of[special], 0);
        put_words(c, &w);
        c->falls = 1;
        return 1;
    }
    case S_CALL: {
        const Node *call = s->expr;
        if (!call->go && strcmp(call->name, "fall_into") == 0) {
            if (call->count != 1) {
                fail(c, s->line, "fall_into takes a function or a message");
                return 0;
            }
            const Node *to = call->items[0];
            if (to->kind == N_FIELD) {
                int index = message_index(c, to, 0);
                if (index < 0) {
                    return 0;
                }
                if (c->message_placed[index]) {
                    fail(c, s->line, "text.%s is placed twice", to->field);
                    return 0;
                }
                c->message_placed[index] = 1;
                const FsMessage *m = &c->messages->items[index];
                place(c, c->message_labels[index]);
                put(c, (uint32_t)c->opcode_of[FS_SPECIAL_FRAME]);
                for (size_t k = 0; k < m->frame_words; k++) {
                    put(c, m->frame[k]);
                }
                put(c, 0x1D);
                fs_buffer_add(&c->body, m->text, m->length);
                static const char zeros[4] = {0, 0, 0, 0};
                fs_buffer_add(&c->body, zeros, 4 - m->length % 4);
                c->falls = 0;
                return 1;
            }
            if (!last) {
                fail(c, s->line, "fall_into(function) must end its function");
                return 0;
            }
            if (to->kind != N_NAME || c->current + 1 >= c->function_count ||
                strcmp(c->functions[c->current + 1].name, to->name) != 0) {
                fail(c, s->line, "fall_into(%s): the next function must be %s",
                     to->kind == N_NAME ? to->name : "?", to->kind == N_NAME ? to->name : "it");
                return 0;
            }
            c->falls = 0; /* said explicitly */
            return 1;
        }
        return emit_command(c, call, s->line, 0);
    }
    }
    return 0;
}

static int emit_block(Compiler *c, const Block *b, int last) {
    for (int i = 0; i < b->count; i++) {
        if (!emit_statement(c, b->items[i], last && i == b->count - 1)) {
            return 0;
        }
    }
    return 1;
}

/* Declares a block's labels for the function being declared. */
static int declare_labels(Compiler *c, const Block *b, int function) {
    for (int i = 0; i < b->count; i++) {
        const Stmt *s = b->items[i];
        if (s->kind == S_LABEL && add_named(c, s->name, function, s->line) < 0) {
            return 0;
        }
        if ((s->then != NULL && !declare_labels(c, s->then, function)) ||
            (s->orelse != NULL && !declare_labels(c, s->orelse, function))) {
            return 0;
        }
    }
    return 1;
}

static const char *entry_name(const Compiler *c, const char *function) {
    for (int i = 0; i < c->rename_count; i++) {
        if (strcmp(c->renames_from[i], function) == 0) {
            return c->renames_to[i];
        }
    }
    return function;
}

typedef struct OutEntry {
    const char *name;
    uint32_t offset;
    int order;
} OutEntry;

static int by_offset(const void *a, const void *b) {
    const OutEntry *x = a, *y = b;
    if (x->offset != y->offset) {
        return x->offset < y->offset ? -1 : 1;
    }
    return x->order - y->order;
}

static int generate(Compiler *c, FsBuffer *out) {
    for (int i = 0; i < 11; i++) {
        c->opcode_of[i] = -1;
    }
    for (int op = 0; op < FS_OPCODES; op++) {
        int special = c->table->op[op].name != NULL ? c->table->op[op].special : 0;
        if (special != FS_SPECIAL_NONE && c->opcode_of[special] < 0) {
            c->opcode_of[special] = op;
        }
    }
    for (int i = 1; i < 11; i++) {
        if (c->opcode_of[i] < 0) {
            fail(c, 0, "the opcode table has no handler for special %d", i);
            return 0;
        }
    }
    for (int i = 0; i < c->function_count; i++) {
        Function *f = &c->functions[i];
        if (opcode_named(c, f->name) >= 0 || binary_token(f->name) >= 0) {
            fail(c, f->line, "function %s has the name of a command", f->name);
            return 0;
        }
        f->label = add_named(c, f->name, -1, f->line);
        if (f->label < 0) {
            return 0;
        }
    }
    for (int i = 0; i < c->function_count; i++) {
        if (!declare_labels(c, c->functions[i].body, i)) {
            return 0;
        }
    }
    c->message_labels = calloc(c->messages->count + 1, sizeof(int));
    c->message_placed = calloc(c->messages->count + 1, sizeof(int));
    for (size_t i = 0; i < c->messages->count; i++) {
        c->message_labels[i] = c->messages->items[i].inline_text ? -1 : new_label(c);
    }

    for (int i = 0; i < c->function_count && !c->failed; i++) {
        const Function *f = &c->functions[i];
        c->current = i;
        c->loop_end = -1;
        place(c, f->label);
        const Block *b = f->body;
        int framed = b->count > 0 && b->items[0]->kind == S_CALL && !b->items[0]->expr->go &&
                     strcmp(b->items[0]->expr->name, "available") == 0;
        if (!f->local && !framed) {
            put(c, (uint32_t)c->opcode_of[FS_SPECIAL_FRAME]);
            put(c, fs_default_frame[0]);
            put(c, fs_default_frame[1]);
            put(c, 0x1D);
        }
        c->falls = 1;
        if (!emit_block(c, b, 1)) {
            break;
        }
        if (c->falls) {
            fail(c, f->line, "function %s runs off its end: end it with return, a jump, or fall_into(the next function)",
                 f->name);
        }
    }
    if (c->failed) {
        return 0;
    }
    static const char zeros[4] = {0, 0, 0, 0};
    for (size_t i = 0; i < c->messages->count; i++) {
        const FsMessage *m = &c->messages->items[i];
        if (m->inline_text || c->message_placed[i]) {
            continue;
        }
        place(c, c->message_labels[i]);
        put(c, (uint32_t)c->opcode_of[FS_SPECIAL_FRAME]);
        for (size_t k = 0; k < m->frame_words; k++) {
            put(c, m->frame[k]);
        }
        put(c, 0x1D);
        fs_buffer_add(&c->body, m->text, m->length);
        fs_buffer_add(&c->body, zeros, 4 - m->length % 4);
    }
    for (size_t i = 0; i < c->pool_count; i++) {
        place(c, c->pool_label[i]);
        fs_buffer_add(&c->body, c->pool_text[i], c->pool_length[i]);
        fs_buffer_add(&c->body, zeros, 1);
    }
    if (c->body.length % 4) {
        fs_buffer_add(&c->body, zeros, 4 - c->body.length % 4);
    }
    for (size_t i = 0; i < c->fixup_count; i++) {
        const Fixup *f = &c->fixups[i];
        int32_t position = c->labels[f->label];
        if (position < 0) {
            fail(c, f->line, "a jump to a place that was never laid out");
            return 0;
        }
        uint32_t value = (uint32_t)(position - (int32_t)f->at);
        if (f->kind == 'G' && value > 0x10000u && value < 0xFFFF0000u) {
            fail(c, f->line, "a goto that jumps more than 64 KiB (the game swaps such an offset): move its target closer");
            return 0;
        }
        uint8_t *p = (uint8_t *)c->body.data + f->at;
        p[0] = (uint8_t)(value >> 24);
        p[1] = (uint8_t)(value >> 16);
        p[2] = (uint8_t)(value >> 8);
        p[3] = (uint8_t)value;
    }

    /* The entry table: the global functions and the named messages, by address. */
    size_t count = 0;
    OutEntry *entries = calloc((size_t)c->function_count + c->messages->count + 1, sizeof(OutEntry));
    for (int i = 0; i < c->function_count; i++) {
        if (!c->functions[i].local) {
            entries[count].name = entry_name(c, c->functions[i].name);
            entries[count].offset = (uint32_t)c->labels[c->functions[i].label];
            entries[count].order = (int)count;
            count++;
        }
    }
    for (size_t i = 0; i < c->messages->count; i++) {
        const FsMessage *m = &c->messages->items[i];
        if (!m->inline_text && m->name != NULL) {
            entries[count].name = m->name;
            entries[count].offset = (uint32_t)c->labels[c->message_labels[i]];
            entries[count].order = (int)count;
            count++;
        }
    }
    qsort(entries, count, sizeof(OutEntry), by_offset);
    uint8_t header[12];
    for (int i = 0; i < 4; i++) {
        header[2 * i] = (uint8_t)(c->date[i] >> 8);
        header[2 * i + 1] = (uint8_t)c->date[i];
    }
    header[8] = (uint8_t)(count >> 24);
    header[9] = (uint8_t)(count >> 16);
    header[10] = (uint8_t)(count >> 8);
    header[11] = (uint8_t)count;
    fs_buffer_add(out, header, sizeof(header));
    for (size_t i = 0; i < count; i++) {
        uint8_t entry[20] = {0};
        size_t n = strlen(entries[i].name);
        if (n > 16) {
            free(entries);
            fail(c, 0, "entry name %s is longer than 16 characters", entries[i].name);
            return 0;
        }
        entry[0] = (uint8_t)(entries[i].offset >> 24);
        entry[1] = (uint8_t)(entries[i].offset >> 16);
        entry[2] = (uint8_t)(entries[i].offset >> 8);
        entry[3] = (uint8_t)entries[i].offset;
        memcpy(entry + 4, entries[i].name, n);
        fs_buffer_add(out, entry, sizeof(entry));
    }
    free(entries);
    fs_buffer_add(out, c->body.data, c->body.length);
    return 1;
}

int fs_compile(const FsTable *table, const FsStrings *strings, const FsMessages *messages, const char *source,
               size_t length, const char *name, FsBuffer *out, char *error, size_t size) {
    Compiler c;
    memset(&c, 0, sizeof(c));
    FsMessages none = {0};
    c.table = table;
    c.strings = strings;
    c.messages = messages != NULL ? messages : &none;
    c.source = source;
    c.length = length;
    c.file = name;
    c.error = error;
    c.error_size = size;
    if (size) {
        error[0] = 0;
    }
    int ok = lex(&c) && parse_chunk(&c) && generate(&c, out);
    for (size_t i = 0; i < c.allocation_count; i++) {
        free(c.allocations[i]);
    }
    free(c.allocations);
    free(c.tokens);
    free(c.functions);
    fs_buffer_free(&c.body);
    free(c.labels);
    free(c.names);
    free(c.fixups);
    free(c.message_labels);
    free(c.message_placed);
    free(c.pool_text);
    free(c.pool_length);
    free(c.pool_label);
    return ok && !c.failed;
}
