/*
 * The path-enumeration check (program_check.h).
 */

#include "program_check.h"

#include "../../formats/enemy_program.h"
#include "enemy_api.h"
#include "script_api_generated.h"

#include "lua.h"
#include "scripting.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { END_CHOICE, END_ERROR, END_DEEP, END_SPIN, END_OUTSIDE, END_BAD_TEST, END_BAD_PICKER, END_LUA, END_PRUNED };

typedef struct Ending {
    int kind;
    int command;
    int picker;
    char message[512];
} Ending;

typedef struct Answers {
    unsigned char answer[SKIES_CHECK_DEPTH];
    int length;      /* answers decided so far on this path */
    int asked;       /* questions asked in the current run */
    short trace[SKIES_CHECK_DEPTH];
    short position[SKIES_CHECK_DEPTH]; /* the disc walk: the step that asked each question */
} Answers;

/*
 * Pruning. Once both copies have asked the same questions, the disc program's future
 * depends only on the step it is at, and the converted Lua's only on the step function
 * it has just entered (the converter's functions keep no state: a step function's
 * locals are the other step functions). So when the Lua enters a step function at a
 * pair (disc step, function) already met on an earlier path, everything after it was
 * walked from there, and the path stops. This turns the walk of a program with loops
 * into a walk of the finite pairs, so it ends with every path covered.
 */
#define SEEN_SLOTS 4096

typedef struct Pruning {
    Answers *answers;
    const short *disc_trace;
    int disc_asked;
    unsigned int seen[SEEN_SLOTS];  /* key + 1; 0 is empty */
    int depth[SEEN_SLOTS];          /* where the pair was first met: after this many answers */
    uint64_t prefix[SEEN_SLOTS];    /* and after these answers (a hash) */
    int pruned;                     /* the Lua run stopped at a pair already walked */
} Pruning;

static uint64_t prefix_hash(const Answers *answers, int count) {
    uint64_t hash = 0xCBF29CE484222325ull;
    for (int i = 0; i < count; i++) {
        hash = (hash ^ answers->answer[i]) * 0x100000001B3ull;
    }
    return hash;
}

/* Whether the pair was met before at another point of the walk (a point with other
 * answers before it); meeting it again at the same point, on a later path through it,
 * is not a repeat. */
static int met_before(Pruning *pruning, unsigned int key, int depth) {
    unsigned int slot = (key * 2654435761u) % SEEN_SLOTS;
    uint64_t prefix = prefix_hash(pruning->answers, depth);
    for (int probe = 0; probe < SEEN_SLOTS; probe++, slot = (slot + 1) % SEEN_SLOTS) {
        if (pruning->seen[slot] == key + 1) {
            return pruning->depth[slot] != depth || pruning->prefix[slot] != prefix;
        }
        if (pruning->seen[slot] == 0) {
            pruning->seen[slot] = key + 1;
            pruning->depth[slot] = depth;
            pruning->prefix[slot] = prefix;
            return 0;
        }
    }
    return 0; /* full: no pruning, only a longer walk */
}

static void watch(void *context, lua_State *L, int line_defined) {
    Pruning *pruning = context;
    Answers *answers = pruning->answers;
    int k = answers->asked;

    if (k >= pruning->disc_asked || memcmp(answers->trace, pruning->disc_trace, sizeof(short) * (size_t)k) != 0) {
        return; /* the disc program is done, or the two differ already: let the run show it */
    }
    if (met_before(pruning, (unsigned int)answers->position[k] << 20 | ((unsigned int)line_defined & 0xFFFFF), k)) {
        pruning->pruned = 1;
        skies_enemy_ai_stop(L);
    }
}

/* The next answer: a decided one, or a new "no". -1 past the depth limit. */
static int next_answer(Answers *answers, int index) {
    if (answers->asked >= SKIES_CHECK_DEPTH) {
        return -1;
    }
    if (answers->asked == answers->length) {
        answers->answer[answers->length++] = 0;
    }
    answers->trace[answers->asked] = (short)index;
    return answers->answer[answers->asked++];
}

/* The disc walk's question, with the step asking it. */
static int disc_answer(Answers *answers, int index, int position) {
    if (answers->asked < SKIES_CHECK_DEPTH) {
        answers->position[answers->asked] = (short)position;
    }
    return next_answer(answers, index);
}

static int canonical_picker(int picker) {
    if (picker == 0xFF || picker == -1) {
        return -1;
    }
    return skies_api_pickers[picker + 1].canonical;
}

/* battle_ai_assign_enemy_command's step loop, with the answers in place of the tests. */
static void walk_disc(const short *program, Answers *answers, Ending *ending) {
    int position = 0;
    memset(ending, 0, sizeof(*ending));
    for (long steps = 0; steps < 100000; steps++) {
        int kind, index, next;
        if (position < 0 || position > SKIES_PROGRAM_STEPS) {
            ending->kind = END_OUTSIDE;
            return;
        }
        kind = position == SKIES_PROGRAM_STEPS ? program[SKIES_PROGRAM_VALUES - 1] : program[position * 3];
        if ((kind == 0 || kind == 1) && position == SKIES_PROGRAM_STEPS) {
            ending->kind = END_OUTSIDE;
            return;
        }
        if (kind == 0) {
            int answer = 1;
            index = program[position * 3 + 1];
            next = program[position * 3 + 2];
            if (index < 0 || index >= SKIES_API_TEST_COUNT) {
                ending->kind = END_BAD_TEST;
                return;
            }
            if (index != SKIES_API_TEST_ALWAYS) {
                answer = disc_answer(answers, skies_api_tests[index].canonical, position);
                if (answer < 0) {
                    ending->kind = END_DEEP;
                    return;
                }
            }
            position = answer ? next - 1 : position + 1;
        } else if (kind == 1) {
            int picker = (unsigned char)program[position * 3 + 2];
            if (picker != 0xFF && picker >= SKIES_API_PICKER_COUNT) {
                ending->kind = END_BAD_PICKER;
                return;
            }
            ending->kind = END_CHOICE;
            ending->command = program[position * 3 + 1];
            ending->picker = canonical_picker(picker);
            return;
        } else {
            ending->kind = END_ERROR;
            return;
        }
    }
    ending->kind = END_SPIN;
}

static int ask_answers(void *context, int index) { return next_answer(context, index); }

static void walk_lua(lua_State *L, int function, Pruning *pruning, Ending *ending) {
    SkiesEnemyAiBackend backend = {ask_answers, pruning->answers};
    int result;

    memset(ending, 0, sizeof(*ending));
    lua_pushvalue(L, function);
    pruning->pruned = 0;
    skies_script_watch_calls(L, watch, pruning);
    result = skies_enemy_ai_decide(L, 0, &backend, &ending->command, &ending->picker, ending->message,
                                   sizeof(ending->message));
    skies_script_watch_calls(L, NULL, NULL);
    if (result == SKIES_AI_STOPPED && pruning->pruned) {
        ending->kind = END_PRUNED;
        return;
    }
    switch (result) {
    case SKIES_AI_DECIDED:
        ending->kind = END_CHOICE;
        ending->picker = canonical_picker(ending->picker);
        break;
    case SKIES_AI_STUCK:
        ending->kind = END_ERROR;
        break;
    case SKIES_AI_STOPPED:
        ending->kind = END_DEEP;
        break;
    default:
        ending->kind = END_LUA;
        break;
    }
}

static void describe(const Ending *ending, char *out, size_t size) {
    switch (ending->kind) {
    case END_CHOICE:
        snprintf(out, size, "command %d, picker %d", ending->command, ending->picker);
        break;
    case END_ERROR:
        snprintf(out, size, "the error loop");
        break;
    case END_DEEP:
        snprintf(out, size, "%d questions without a choice", SKIES_CHECK_DEPTH);
        break;
    case END_SPIN:
        snprintf(out, size, "a loop that asks nothing");
        break;
    case END_OUTSIDE:
        snprintf(out, size, "a step outside the record");
        break;
    case END_BAD_TEST:
        snprintf(out, size, "a test the table does not have");
        break;
    case END_BAD_PICKER:
        snprintf(out, size, "a picker the table does not have");
        break;
    default:
        snprintf(out, size, "a Lua error: %s", ending->message);
        break;
    }
}

static void write_trace(const short *trace, const unsigned char *answer, int count, char *out, size_t size) {
    size_t n = 0;
    out[0] = 0;
    for (int i = 0; i < count && n + 48 < size; i++) {
        n += (size_t)snprintf(out + n, size - n, "%s%s=%s", i ? ", " : "", skies_api_tests[trace[i]].lua,
                              answer[i] ? "yes" : "no");
    }
    if (count == 0) {
        snprintf(out, size, "no questions");
    }
}

int skies_enemy_program_check(lua_State *L, const short *program, SkiesProgramCheck *result) {
    int function = lua_gettop(L);
    static Answers answers;
    static Pruning pruning;
    short disc_trace[SKIES_CHECK_DEPTH];
    int ok = 1;

    memset(result, 0, sizeof(*result));
    memset(&answers, 0, sizeof(answers));
    memset(&pruning, 0, sizeof(pruning));
    pruning.answers = &answers;
    pruning.disc_trace = disc_trace;
    for (;;) {
        Ending disc, lua;
        int disc_asked;

        answers.asked = 0;
        walk_disc(program, &answers, &disc);
        disc_asked = answers.asked;
        memcpy(disc_trace, answers.trace, sizeof(short) * (size_t)disc_asked);
        pruning.disc_asked = disc_asked;
        answers.asked = 0;
        walk_lua(L, function, &pruning, &lua);
        result->paths++;
        if (lua.kind == END_PRUNED) {
            /* Equal so far, and the rest was walked from the same pair: nothing after
             * this question needs another path. */
            answers.length = answers.asked;
        } else if (disc.kind == END_DEEP) {
            result->deep = 1;
        }
        if (lua.kind != END_PRUNED && (disc_asked != answers.asked || memcmp(disc_trace, answers.trace, sizeof(short) * (size_t)disc_asked) != 0 ||
            disc.kind != lua.kind ||
            (disc.kind == END_CHOICE && (disc.command != lua.command || disc.picker != lua.picker)))) {
            char a[160], b[600], disc_questions[600], lua_questions[600];
            describe(&disc, a, sizeof(a));
            describe(&lua, b, sizeof(b));
            write_trace(disc_trace, answers.answer, disc_asked, disc_questions, sizeof(disc_questions));
            write_trace(answers.trace, answers.answer, answers.asked, lua_questions, sizeof(lua_questions));
            snprintf(result->message, sizeof(result->message),
                     "path %d: the disc program asked %s and ended in %s; the Lua asked %s and ended in %s",
                     result->paths, disc_questions, a, lua_questions, b);
            ok = 0;
            break;
        }
        /* The next path: the last "no" becomes "yes", and everything after it is undecided. */
        while (answers.length > 0 && answers.answer[answers.length - 1] == 1) {
            answers.length--;
        }
        if (answers.length == 0) {
            result->complete = 1;
            break;
        }
        answers.answer[answers.length - 1] = 1;
        if (result->paths >= SKIES_CHECK_PATHS) {
            break;
        }
    }
    lua_settop(L, function - 1);
    return ok;
}
