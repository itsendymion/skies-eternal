/*
 * --cheat <file>: memory writes at given frames, so a scripted run sets what a Dolphin
 * run sets with the automation service's write_memory or an Action Replay code, and
 * the two stay comparable (docs/cheats.md has the format).
 *
 * Addresses are the console's: a write lands where the port keeps that retail byte,
 * in the game's view of the data (src/formats/retail_data.c,
 * skies_retail_write_target). A heap record is addressed through the retail pointer
 * that holds it, [POINTER]+OFFSET, since the port's heap is laid out differently from
 * the console's; the pointer is read when the write is made. The port's own MEM1 is
 * also reachable by guest address (0x90000000 plus the offset, decision 0008), which
 * has no console counterpart. Writes are made at the VI frame boundary
 * (src/host/vi.c), after frame N is presented and before the game's next frame
 * runs, so a write at frame N is seen by the same frame logic as a --press at frame N,
 * and under --fast every run applies it at the same point.
 */

#include "platform.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::cheat"
#define FOREVER UINT_MAX

typedef enum {
    TARGET_RETAIL,  /* retail data: bytes placed once, at startup */
    TARGET_GUEST,   /* the port's MEM1 by guest address: placed when applied */
    TARGET_POINTER, /* [pointer] + offset into the port's MEM1: placed when applied */
} TargetKind;

typedef struct Cheat {
    unsigned int first;   /* first presented frame it applies at */
    unsigned int last;    /* last one, inclusive; FOREVER for "+" and AR codes */
    TargetKind kind;
    unsigned int address; /* retail or guest address; for TARGET_POINTER, the pointer's */
    unsigned int offset;  /* TARGET_POINTER: bytes past the pointer */
    unsigned int size;    /* bytes: 1, 2 or 4 */
    unsigned int value;
    int or_bits;          /* VALUE written as |VALUE: set those bits, keep the others */
    int clear_bits;       /* VALUE written as &~VALUE: clear those bits, keep the others */
    int watch;            /* VALUE written as ?: write nothing, log the value when it changes */
    unsigned int seen;    /* watch: the value last logged */
    unsigned int line;
    unsigned char *bytes[4]; /* host byte for each value byte, most significant first */
    void *slot;              /* TARGET_POINTER: the host slot holding the pointer */
    int slot_is_host;        /* ... a host pointer, or a u32 guest or retail address */
    int logged;
    int warned;
} Cheat;

static Cheat *cheats;
static unsigned int cheat_count;
static unsigned int cheat_capacity;
static const char *cheat_path;

static int add(const Cheat *cheat) {
    if (cheat_count == cheat_capacity) {
        unsigned int capacity = cheat_capacity ? cheat_capacity * 2 : 16;
        Cheat *grown = realloc(cheats, sizeof(*grown) * capacity);
        if (grown == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "out of memory reading %s", cheat_path);
            return 0;
        }
        cheats = grown;
        cheat_capacity = capacity;
    }
    cheats[cheat_count++] = *cheat;
    return 1;
}

static const char hex_digits[] = "0123456789abcdefABCDEF";

/* Hex digits (0x optional, at most 8) up to `stop` or the end of `text`. */
static int parse_hex_until(const char *text, const char **end, char stop, unsigned long *value) {
    size_t length;
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text += 2;
    }
    length = strspn(text, hex_digits);
    if (length == 0 || length > 8 || (text[length] != '\0' && text[length] != stop)) {
        return 0;
    }
    *value = strtoul(text, NULL, 16);
    *end = text + length;
    return 1;
}

/* A whole token of hex digits, with or without 0x. */
static int parse_hex(const char *token, unsigned long *value) {
    const char *end;
    return parse_hex_until(token, &end, '\0', value);
}

static int parse_decimal(const char *text, const char **end, unsigned int *value) {
    char *stop;
    unsigned long parsed;
    if (*text < '0' || *text > '9') {
        return 0;
    }
    errno = 0;
    parsed = strtoul(text, &stop, 10);
    if (errno != 0 || parsed >= FOREVER) {
        return 0;
    }
    *value = (unsigned int)parsed;
    *end = stop;
    return 1;
}

static int fail(unsigned int line, const char *message, const char *text) {
    skies_log(SKIES_LOG_ERROR, MODULE, "%s:%u: %s: \"%s\"", cheat_path, line, message, text);
    return 0;
}

/* ADDRESS, or [POINTER] or [POINTER]+OFFSET. */
static int parse_address(const char *token, Cheat *cheat) {
    unsigned long address, offset = 0;
    const char *end;

    if (token[0] != '[') {
        if (!parse_hex(token, &address)) {
            return 0;
        }
        cheat->kind = address >= SKIES_GUEST_MEM1 && address - SKIES_GUEST_MEM1 < SKIES_MEM1_SIZE ? TARGET_GUEST
                                                                                                 : TARGET_RETAIL;
        cheat->address = (unsigned int)address;
        return 1;
    }
    if (!parse_hex_until(token + 1, &end, ']', &address) || *end != ']') {
        return 0;
    }
    end++;
    if (*end == '+') {
        if (!parse_hex(end + 1, &offset)) {
            return 0;
        }
    } else if (*end != '\0') {
        return 0;
    }
    cheat->kind = TARGET_POINTER;
    cheat->address = (unsigned int)address;
    cheat->offset = (unsigned int)offset;
    return 1;
}

/* FRAME[-LAST|+] SIZE ADDRESS VALUE */
static int parse_entry(unsigned int line, char *tokens[4], const char *text) {
    Cheat cheat = {.line = line};
    const char *end;
    unsigned long size, value;
    char *stop;

    if (!parse_decimal(tokens[0], &end, &cheat.first)) {
        return fail(line, "expected FRAME, FRAME-LAST or FRAME+ (decimal)", text);
    }
    cheat.last = cheat.first;
    if (*end == '+' && end[1] == '\0') {
        cheat.last = FOREVER;
    } else if (*end == '-') {
        if (!parse_decimal(end + 1, &end, &cheat.last) || *end != '\0' || cheat.last < cheat.first) {
            return fail(line, "expected FRAME-LAST with LAST at or after FRAME", text);
        }
    } else if (*end != '\0') {
        return fail(line, "expected FRAME, FRAME-LAST or FRAME+ (decimal)", text);
    }
    size = strtoul(tokens[1], &stop, 10);
    if (*stop != '\0' || (size != 8 && size != 16 && size != 32)) {
        return fail(line, "SIZE must be 8, 16 or 32 (bits)", text);
    }
    if (!parse_address(tokens[2], &cheat)) {
        return fail(line, "ADDRESS must be a hex address such as 0x8030BB40, or [POINTER]+OFFSET such as "
                    "[0x80309DE4]+0x14", text);
    }
    if (strcmp(tokens[3], "?") == 0) {
        cheat.watch = 1;
        cheat.size = (unsigned int)size / 8;
        return add(&cheat);
    }
    if (tokens[3][0] == '|') {
        cheat.or_bits = 1;
        tokens[3]++;
    } else if (tokens[3][0] == '&' && tokens[3][1] == '~') {
        cheat.clear_bits = 1;
        tokens[3] += 2;
    }
    if (!parse_hex(tokens[3], &value) || (size < 32 && value >> size != 0)) {
        return fail(line, "VALUE must be hex (|VALUE to set bits, &~VALUE to clear them) and fit in SIZE bits",
                    text);
    }
    cheat.size = (unsigned int)size / 8;
    cheat.value = (unsigned int)value;
    return add(&cheat);
}

/* An Action Replay code line, decrypted ("raw"): AAAAAAAA VVVVVVVV, applied every frame
 * as Dolphin applies an enabled code. The address is 0x80000000 | (AAAAAAAA &
 * 0x01FFFFFF). Supported: the RAM writes and fills (subtype 0: 00/01 8-bit, value
 * NNNNNNyy written to N + 1 bytes; 02/03 16-bit, NNNNyyyy to N + 1 halfwords; 04/05
 * 32-bit) and the writes to a pointer (subtype 1: 40/41 8-bit, value OOOOOOyy writes
 * yy at the pointer + O; 42/43 16-bit, OOOOyyyy writes yyyy at the pointer + 2 * O;
 * 44/45 32-bit, at the pointer), as Dolphin's ActionReplay.cpp does them. */
static int parse_action_replay(unsigned int line, char *tokens[2], const char *text) {
    unsigned long code, value;
    unsigned int kind, size, count = 1, offset = 0, i;
    int pointer = 0;

    if (strlen(tokens[0]) != 8 || strlen(tokens[1]) != 8 || strspn(tokens[0], hex_digits) != 8 ||
        strspn(tokens[1], hex_digits) != 8 || !parse_hex(tokens[0], &code) || !parse_hex(tokens[1], &value)) {
        return fail(line, "expected FRAME[-LAST|+] SIZE ADDRESS VALUE, or an Action Replay line of two 8-digit hex "
                    "words", text);
    }
    if (code == 0) {
        return fail(line, "Action Replay zero codes (00000000 ...: end, conditional and master-code control) are "
                    "not supported", text);
    }
    kind = (unsigned int)(code >> 25); /* subtype (2 bits), type (3) and size (2) */
    switch (kind) {
    case 0x00: /* write and fill, 8-bit */
        size = 1;
        count = (unsigned int)(value >> 8) + 1;
        value &= 0xFF;
        break;
    case 0x01: /* 16-bit */
        size = 2;
        count = (unsigned int)(value >> 16) + 1;
        value &= 0xFFFF;
        break;
    case 0x02: /* 32-bit */
        size = 4;
        break;
    case 0x20: /* write to pointer, 8-bit */
        size = 1;
        pointer = 1;
        offset = (unsigned int)(value >> 8);
        value &= 0xFF;
        break;
    case 0x21: /* 16-bit */
        size = 2;
        pointer = 1;
        offset = (unsigned int)(value >> 16) << 1;
        value &= 0xFFFF;
        break;
    case 0x22: /* 32-bit */
        size = 4;
        pointer = 1;
        break;
    default:
        return fail(line, "only Action Replay RAM writes (codes starting 00 to 05) and writes to a pointer (40 to "
                    "45) are supported, not float writes, increments, conditionals or other code types", text);
    }
    if (count > 0x10000) {
        return fail(line, "the Action Replay fill count is too large", text);
    }
    for (i = 0; i < count; i++) {
        Cheat cheat = {
            .first = 0,
            .last = FOREVER,
            .kind = pointer ? TARGET_POINTER : TARGET_RETAIL,
            .address = 0x80000000u | (((unsigned int)code & 0x01FFFFFFu) + i * size),
            .offset = offset,
            .size = size,
            .value = (unsigned int)value,
            .line = line,
        };
        if (!add(&cheat)) {
            return 0;
        }
    }
    return 1;
}

int skies_cheats_load(const char *path) {
    char text[512];
    unsigned int line = 0;
    FILE *file = fopen(path, "r");

    cheat_path = path;
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--cheat: cannot open %s: %s", path, strerror(errno));
        return 0;
    }
    while (fgets(text, sizeof(text), file) != NULL) {
        char copy[512];
        char *tokens[5];
        char *token;
        char *comment;
        int count = 0;
        int ok;

        line++;
        if (strchr(text, '\n') == NULL && !feof(file)) {
            fclose(file);
            return fail(line, "line too long", text);
        }
        text[strcspn(text, "\r\n")] = '\0';
        comment = strchr(text, '#');
        if (comment != NULL) {
            *comment = '\0';
        }
        snprintf(copy, sizeof(copy), "%s", text);
        for (token = strtok(copy, " \t"); token != NULL && count < 5; token = strtok(NULL, " \t")) {
            tokens[count++] = token;
        }
        if (count == 0 || tokens[0][0] == '$') { /* blank, comment, or an AR code's name */
            continue;
        }
        if (count == 4) {
            ok = parse_entry(line, tokens, text);
        } else if (count == 2) {
            ok = parse_action_replay(line, tokens, text);
        } else {
            ok = fail(line, "expected FRAME[-LAST|+] SIZE ADDRESS VALUE, or an Action Replay line AAAAAAAA "
                      "VVVVVVVV", text);
        }
        if (!ok) {
            fclose(file);
            return 0;
        }
    }
    fclose(file);
    skies_log(SKIES_LOG_INFO, MODULE, "%u writes from %s", cheat_count, path);
    return 1;
}

int skies_cheats_resolve(void) {
    unsigned int i;

    for (i = 0; i < cheat_count; i++) {
        Cheat *cheat = &cheats[i];
        char why[384];

        switch (cheat->kind) {
        case TARGET_GUEST:
            if (cheat->size > SKIES_MEM1_SIZE - (cheat->address - SKIES_GUEST_MEM1)) {
                skies_log(SKIES_LOG_ERROR, MODULE, "%s:%u: 0x%08X: the write runs past the end of MEM1", cheat_path,
                          cheat->line, cheat->address);
                return 0;
            }
            break;
        case TARGET_POINTER:
            cheat->slot = skies_retail_pointer_slot(cheat->address, &cheat->slot_is_host, why, sizeof(why));
            if (cheat->slot == NULL) {
                skies_log(SKIES_LOG_ERROR, MODULE, "%s:%u: the port has no pointer at 0x%08X: %s", cheat_path,
                          cheat->line, cheat->address, why);
                return 0;
            }
            break;
        case TARGET_RETAIL:
            if (!skies_retail_write_target(cheat->address, cheat->size, cheat->bytes, why, sizeof(why))) {
                skies_log(SKIES_LOG_ERROR, MODULE, "%s:%u: the port has no place for a %u-bit write at 0x%08X: %s",
                          cheat_path, cheat->line, cheat->size * 8, cheat->address, why);
                return 0;
            }
            break;
        }
    }
    return 1;
}

static void warn_once(Cheat *cheat, unsigned int frame, const char *message) {
    if (!cheat->warned) {
        cheat->warned = 1;
        skies_log(SKIES_LOG_WARNING, MODULE, "%s:%u: frame %u: %s; skipped", cheat_path, cheat->line, frame, message);
    }
}

/* Places a write in the port's MEM1 when it is made: MEM1 exists once the game's
 * OSInit runs, and a pointer changes as the game allocates. Heap records are in host
 * byte order, so the value is stored in host order at the write's size. */
static int place_in_mem1(Cheat *cheat, unsigned int frame, unsigned int *guest) {
    unsigned char *mem1 = skies_host_address(SKIES_GUEST_MEM1);
    unsigned char *host;
    unsigned int k;

    if (mem1 == NULL) { /* frame 0, before the game's OSInit: nothing there to write yet */
        return 0;
    }
    if (cheat->kind == TARGET_GUEST) {
        host = mem1 + (cheat->address - SKIES_GUEST_MEM1);
    } else {
        unsigned char *pointer;
        if (cheat->slot_is_host) {
            memcpy(&pointer, cheat->slot, sizeof(pointer));
        } else {
            unsigned int value;
            memcpy(&value, cheat->slot, sizeof(value));
            pointer = value != 0 ? skies_host_address(value) : NULL;
        }
        if (pointer == NULL) {
            warn_once(cheat, frame, "the pointer is NULL");
            return 0;
        }
        host = pointer + cheat->offset;
        if (host < mem1 || host >= mem1 + SKIES_MEM1_SIZE || cheat->size > (size_t)(mem1 + SKIES_MEM1_SIZE - host)) {
            warn_once(cheat, frame, "the pointer plus the offset is outside MEM1 (only heap records are written "
                                    "through a pointer)");
            return 0;
        }
    }
    for (k = 0; k < cheat->size; k++) {
        cheat->bytes[k] = host + cheat->size - 1 - k;
    }
    *guest = SKIES_GUEST_MEM1 + (unsigned int)(host - mem1);
    return 1;
}

void skies_cheats_apply(unsigned int frame) {
    unsigned int i, k;

    for (i = 0; i < cheat_count; i++) {
        Cheat *cheat = &cheats[i];
        unsigned int guest = cheat->address;

        if (frame < cheat->first || frame > cheat->last) {
            continue;
        }
        if (cheat->kind != TARGET_RETAIL && !place_in_mem1(cheat, frame, &guest)) {
            continue;
        }
        if (cheat->watch) {
            unsigned int now = 0;
            for (k = 0; k < cheat->size; k++) {
                now = now << 8 | *cheat->bytes[k];
            }
            if (!cheat->logged || now != cheat->seen) {
                cheat->logged = 1;
                cheat->seen = now;
                skies_log(SKIES_LOG_INFO, MODULE, "frame %u: watch %u-bit 0x%08X%s = 0x%0*X (%s:%u)", frame,
                          cheat->size * 8, cheat->address, cheat->kind == TARGET_POINTER ? " (pointer)" : "",
                          (int)cheat->size * 2, now, cheat_path, cheat->line);
            }
            continue;
        }
        for (k = 0; k < cheat->size; k++) {
            unsigned char byte = (unsigned char)(cheat->value >> (8 * (cheat->size - 1 - k)));
            if (cheat->or_bits) {
                byte = (unsigned char)(*cheat->bytes[k] | byte);
            } else if (cheat->clear_bits) {
                byte = (unsigned char)(*cheat->bytes[k] & ~byte);
            }
            *cheat->bytes[k] = byte;
        }
        if (!cheat->logged) {
            cheat->logged = 1;
            if (cheat->kind == TARGET_POINTER) {
                skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: %u-bit [0x%08X]+0x%X (guest 0x%08X) = 0x%0*X (%s:%u)",
                          frame, cheat->size * 8, cheat->address, cheat->offset, guest, (int)cheat->size * 2,
                          cheat->value, cheat_path, cheat->line);
            } else {
                skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: %u-bit 0x%08X = 0x%0*X (%s:%u)", frame, cheat->size * 8,
                          cheat->address, (int)cheat->size * 2, cheat->value, cheat_path, cheat->line);
            }
        }
    }
}
