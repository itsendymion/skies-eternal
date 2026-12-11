/*
 * --quick-moonfish (docs/quick-move.md): one feeding at Doc's gives Maria's bird several
 * Moonfish.
 *
 * The feeding scene is field/me260a.sct. Its doc00_main01 asks whether to feed the bird;
 * on yes it feeds one fish (the fed count, byte[110], up by one; one Moonfish, item 360,
 * taken), plays the bird growing (hama_big01, which adds 0.46 to its size, table[80]) or,
 * at 6, 12, 18 and 24 fish, changing form (hama_change01), lets it cough up the gift for
 * that count (hama_item01, then hama_iget, which switches on byte[110]), and runs event_chk,
 * which plays a story scene at 2, 14, 19, 22 and 24 fish. me260aq00 then offers another
 * round while fish are left, except at 13 and 21, where Doc stops until the story allows
 * more (flags 0x13C and 0x250). One fish, five or so messages and two animations a round.
 *
 * The change keeps every count's outcome and adds rounds' worth of fish to one:
 *
 * - After doc00_main01 has fed its fish, qmf_feed feeds more, one at a time, while fish
 *   are left and the count reached is none of the places a round must end: a change of
 *   form (6, 12, 18, 24), a story scene event_chk would start, or one of Doc's stops at 13
 *   and 21. The tests are event_chk's and me260aq00's own. Each fish adds its 0.46 to the
 *   size, as its own round's hama_big01 would have, so the one growth that follows takes
 *   the bird to the size the separate rounds would have; the round's last fish then grows
 *   or changes it as the disc's code does.
 * - The line that tells of the fish given ("You gave the "Moonfish" to Maria's bird."),
 *   said before the feeding, moves after qmf_feed, into qmf_say, which says "You gave 2
 *   "Moonfish" ..." and so on to 6 (the most a round can feed) when the round fed more than
 *   one. Those lines are added to the scene's text table, made from the disc's own line with
 *   "the " replaced by the count, so the box's codes and quotation marks are the disc's.
 *   Nothing happens on screen between the line's old place and its new one.
 * - In place of doc00_main01's event_chk, qmf_gifts first pays out the gifts of the extra
 *   fish, running hama_iget for each count they took the bird through, then runs event_chk.
 *
 * The extra fish are counted in byte[250], one of the slot bytes the game clears when the
 * player leaves for another area (field_script_scene_teardown), which the scene does not
 * use. So a round, its gifts and the scenes come in the order the separate rounds would
 * give them, with the gifts of the earlier fish after the last one's.
 *
 * The change is made to the scene's Lua as fs_decompile writes it, found by its lines; on
 * a script where they are not where the USA disc has them, nothing is changed.
 */

#include "moonfish.h"

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* What is added at the end of the script: two functions, compiled as entries. */
static const char added[] =
    "\n"
    "-- Added by Skies Eternal for --quick-moonfish (docs/quick-move.md); not on the disc.\n"
    "-- More fish in this round while the count needs no round of its own.\n"
    "function qmf_feed()\n"
    "  byte.b250 = 0\n"
    "  ::more::\n"
    "  if byte.b110 >= 24 or byte.b110 == 6 or byte.b110 == 12 or byte.b110 == 18 then return end\n"
    "  if flag(flags.f0245) == 0 and byte.b110 >= 2 then return end\n"
    "  if flag(flags.f0246) == 0 and byte.b110 >= 14 and flag(flags.f013C) == 1 then return end\n"
    "  if flag(flags.f0246) == 0 and byte.b110 == 13 and flag(flags.f013C) == 0 then return end\n"
    "  if flag(flags.f0247) == 0 and byte.b110 >= 19 then return end\n"
    "  if flag(flags.f0248) == 0 and byte.b110 >= 22 and flag(flags.f0250) == 1 then return end\n"
    "  if flag(flags.f0248) == 0 and byte.b110 == 21 and flag(flags.f0250) == 0 then return end\n"
    "  get_item_count(360)\n"
    "  if var.v36 == 0 then return end\n"
    "  tbl.t80 = tbl.t80 + 0.46\n"
    "  byte.b250 = byte.b250 + 1\n"
    "  byte.b110 = byte.b110 + 1\n"
    "  take_item(360)\n"
    "  goto more\n"
    "end\n"
    "\n"
    "-- The extra fish's gifts, count by count, then the story scenes.\n"
    "function qmf_gifts()\n"
    "  byte.b110 = byte.b110 - byte.b250\n"
    "  ::gift::\n"
    "  if byte.b250 > 0 then\n"
    "    hama_iget()\n"
    "    byte.b110 = byte.b110 + 1\n"
    "    byte.b250 = byte.b250 - 1\n"
    "    goto gift\n"
    "  end\n"
    "  event_chk()\n"
    "  return\n"
    "end\n";

/* A line of text: [start, end) without its newline. */
typedef struct Line {
    const char *start;
    const char *end;
} Line;

static int next_line(const char *limit, const char **at, Line *line) {
    if (*at >= limit) {
        return 0;
    }
    line->start = *at;
    const char *newline = memchr(*at, '\n', (size_t)(limit - *at));
    line->end = newline != NULL ? newline : limit;
    *at = newline != NULL ? newline + 1 : limit;
    return 1;
}

/* The line, its indentation and trailing blanks left out, equals `want`. */
static int line_is(const Line *line, const char *want) {
    const char *a = line->start, *b = line->end;
    while (a < b && (*a == ' ' || *a == '\t')) {
        a++;
    }
    while (b > a && isspace((unsigned char)b[-1])) {
        b--;
    }
    return (size_t)(b - a) == strlen(want) && memcmp(a, want, (size_t)(b - a)) == 0;
}

static const uint32_t *line_frame_or_null(const uint32_t *frame, size_t words) {
    return words != 0 ? frame : NULL;
}

static size_t indent_of(const Line *line) {
    size_t n = 0;
    while (line->start + n < line->end && (line->start[n] == ' ' || line->start[n] == '\t')) {
        n++;
    }
    return n;
}

/* The most fish a round can feed: the widest gap between two counts that end a round
 * (6 to 12). */
#define MOST_IN_A_ROUND 6

/* A space in a message: the disc's lines write it as byte 0x7F (fs_speaker_split). */
static int is_space(uint8_t c) {
    return c == ' ' || c == 0x7F;
}

/* Where "You gave the " starts in `text` (each space a ' ' or 0x7F), or -1. */
static long find_gave(const uint8_t *text, size_t length) {
    static const char *const words[] = {"You", "gave", "the"};
    for (size_t i = 0; i < length; i++) {
        size_t at = i;
        int matched = 1;
        for (int w = 0; w < 3 && matched; w++) {
            size_t n = strlen(words[w]);
            matched = at + n < length && memcmp(text + at, words[w], n) == 0 && is_space(text[at + n]);
            at += n + 1;
        }
        if (matched) {
            return (long)i;
        }
    }
    return -1;
}

/*
 * The round's own line for 2 to MOST_IN_A_ROUND fish, made from the scene's line `key`
 * ("You gave the "Moonfish" to Maria's bird.") with "the" replaced by the count, so the
 * box's codes, its spaces and the quotation marks stay the disc's. Returns 0 when the
 * line is not there or not as the USA disc has it.
 */
static int add_count_lines(FsMessages *messages, const char *key) {
    FsMessage *line = fs_messages_find(messages, key);
    if (line == NULL || line->name == NULL || line->inline_text) {
        return 0;
    }
    long found = find_gave(line->text, line->length);
    if (found < 0) {
        return 0;
    }
    size_t before = (size_t)found + strlen("You gave "); /* where "the" starts */
    size_t after = before + strlen("the");               /* the space after it, kept */
    /* Copied: adding to the table can move `line`. */
    FsBuffer original = {0};
    fs_buffer_add(&original, line->text, line->length);
    uint32_t frame[16];
    size_t frame_words = line->frame_words < 16 ? line->frame_words : 16;
    if (line->frame != NULL) {
        memcpy(frame, line->frame, frame_words * sizeof(uint32_t));
    }
    for (int count = 2; count <= MOST_IN_A_ROUND; count++) {
        char name[16], number[8];
        FsBuffer text = {0};
        snprintf(name, sizeof(name), "qmf_gave%d", count);
        snprintf(number, sizeof(number), "%d", count);
        fs_buffer_add(&text, original.data, before);
        fs_buffer_add(&text, number, strlen(number));
        fs_buffer_add(&text, original.data + after, original.length - after);
        fs_messages_add(messages, name, name, (const uint8_t *)text.data, text.length,
                        line_frame_or_null(frame, frame_words), frame_words);
        fs_buffer_free(&text);
    }
    fs_buffer_free(&original);
    return 1;
}

int skies_moonfish_patch(const char *lua, size_t length, FsMessages *messages, FsBuffer *out, char *error,
                         size_t size) {
    static const char header[] = "function doc00_main01()";
    const char *limit = lua + length;
    const char *function = NULL;
    const char *at = lua;
    Line line;

    /* doc00_main01, from its first line to the `end` that closes it (at column 0). */
    while (next_line(limit, &at, &line)) {
        if ((size_t)(line.end - line.start) >= sizeof(header) - 1 &&
            memcmp(line.start, header, sizeof(header) - 1) == 0 && line_is(&line, header)) {
            function = line.start;
            break;
        }
    }
    if (function == NULL) {
        snprintf(error, size, "it has no doc00_main01");
        return 0;
    }
    const char *function_end = NULL;
    while (next_line(limit, &at, &line)) {
        if (line.end - line.start >= 3 && memcmp(line.start, "end", 3) == 0 && line_is(&line, "end")) {
            function_end = line.end;
            break;
        }
    }
    if (function_end == NULL) {
        snprintf(error, size, "doc00_main01 has no end");
        return 0;
    }

    /* Its feeding (the count up by one, then one Moonfish taken) and its event_chk, each
     * exactly once, and the line said just before the feeding. */
    const char *feed_end = NULL, *check = NULL, *check_end = NULL;
    Line said = {NULL, NULL};
    size_t feed_indent = 0, check_indent = 0;
    int feeds = 0, checks = 0;
    Line before_previous = {NULL, NULL}, previous = {NULL, NULL};
    at = function;
    while (next_line(function_end, &at, &line)) {
        if (line_is(&line, "take_item(360)") && previous.start != NULL &&
            line_is(&previous, "byte.b110 = byte.b110 + 1")) {
            feeds++;
            feed_end = line.end;
            feed_indent = indent_of(&line);
            said = before_previous;
        }
        if (line_is(&line, "event_chk()")) {
            checks++;
            check = line.start;
            check_end = line.end;
            check_indent = indent_of(&line);
        }
        before_previous = previous;
        previous = line;
    }
    if (feeds != 1 || checks != 1 || check < feed_end) {
        snprintf(error, size, "doc00_main01 is not as the USA disc has it (%d feedings, %d event_chk calls)", feeds,
                 checks);
        return 0;
    }

    /* The line said before the feeding, `say(text.KEY, ARGS)`: when it is the one telling of
     * the fish given, it moves after the round's feeding and says the round's count. */
    char key[64] = "", rest[64] = "";
    int count_lines = 0;
    if (said.start != NULL) {
        const char *a = said.start + indent_of(&said), *b = said.end;
        while (b > a && isspace((unsigned char)b[-1])) {
            b--;
        }
        const char *comma = memchr(a, ',', (size_t)(b - a));
        size_t prefix = strlen("say(text.");
        if ((size_t)(b - a) > prefix && memcmp(a, "say(text.", prefix) == 0 && comma != NULL && b[-1] == ')' &&
            (size_t)(comma - a - prefix) < sizeof(key) && (size_t)(b - comma) < sizeof(rest)) {
            memcpy(key, a + prefix, (size_t)(comma - a - (ptrdiff_t)prefix));
            key[comma - a - (ptrdiff_t)prefix] = 0;
            memcpy(rest, comma, (size_t)(b - comma));
            rest[b - comma] = 0;
            count_lines = add_count_lines(messages, key);
        }
    }

    /* The script up to the feeding (without the line said before it, when that moves), the
     * calls to qmf_feed and qmf_say, on to event_chk, qmf_gifts in its place, the rest,
     * and the added functions. */
    out->length = 0;
    if (count_lines) {
        fs_buffer_add(out, lua, (size_t)(said.start - lua));
        fs_buffer_add(out, said.end + 1, (size_t)(feed_end - (said.end + 1)));
    } else {
        fs_buffer_add(out, lua, (size_t)(feed_end - lua));
    }
    fs_buffer_printf(out, "\n%*sqmf_feed()", (int)feed_indent, "");
    if (count_lines) {
        fs_buffer_printf(out, "\n%*sqmf_say()", (int)feed_indent, "");
    }
    fs_buffer_add(out, feed_end, (size_t)(check - feed_end));
    fs_buffer_printf(out, "%*sqmf_gifts()", (int)check_indent, "");
    fs_buffer_add(out, check_end, (size_t)(limit - check_end));
    fs_buffer_add(out, added, sizeof(added) - 1);
    if (count_lines) {
        fs_buffer_printf(out,
                         "\n-- The line telling of the fish given, with the round's count.\n"
                         "function qmf_say()\n");
        for (int count = 2; count <= MOST_IN_A_ROUND; count++) {
            fs_buffer_printf(out, "  %s byte.b250 == %d then\n    say(text.qmf_gave%d%s\n",
                             count == 2 ? "if" : "elseif", count - 1, count, rest);
        }
        fs_buffer_printf(out, "  else\n    say(text.%s%s\n  end\n  return\nend\n", key, rest);
    }
    return 1;
}
