/*
 * The path-enumeration check (docs/design/enemy-scripts.md, "Proving the scripts play as
 * the disc does"; docs/enemy-scripts.md).
 *
 * A disc program and its Lua are both decision procedures over the answers to their
 * questions. The check runs both against a list of answers, records which questions
 * each asked in which order and what it chose, and walks every list of answers depth
 * first: a path ends at a choice, the error loop, or 256 questions. The two must agree
 * on every path, question for question.
 *
 * A program with a loop has endless paths. The walk stops a path when the Lua enters a
 * step function at a point where the disc program is at a step, and that pair (disc
 * step, Lua step function) was met on an earlier path after other answers: what can
 * follow was walked from there. The converter's step functions keep no state, so the
 * pair is all either side remembers, and the walk then covers every path of any length
 * by covering the finitely many pairs (`complete`). A hand-written script that keeps
 * state in variables is outside that argument; the check is for the converter's output.
 *
 * A question asked of one copy of a test is the
 * same question as one asked of another copy (the same_as entries of
 * config/script_api.json), and test 30 (always) asks nothing. Pickers 22 and -1 both
 * mean the enemy itself.
 *
 * The disc's side is a model of battle_ai_assign_enemy_command's step loop (board_ai.c);
 * --check-scripts compares the Lua with the real loop during play.
 */

#ifndef SKIES_PROGRAM_CHECK_H
#define SKIES_PROGRAM_CHECK_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lua_State lua_State;

#define SKIES_CHECK_DEPTH 256         /* questions on one path */
#define SKIES_CHECK_PATHS (1 << 16)   /* paths before the walk stops, not finished */

typedef struct SkiesProgramCheck {
    int paths;         /* paths walked */
    int complete;      /* every path was covered (else SKIES_CHECK_PATHS stopped the walk) */
    int deep;          /* some path reached SKIES_CHECK_DEPTH questions before a repeat */
    char message[1536]; /* the first difference, or why the check could not run */
} SkiesProgramCheck;

/*
 * Checks the ai function on top of the stack (popped) against the program (the 64
 * steps' values and the end marker, SKIES_PROGRAM_VALUES). Returns 1 when they agree on
 * every path walked.
 */
int skies_enemy_program_check(lua_State *L, const short *program, SkiesProgramCheck *result);

#ifdef __cplusplus
}
#endif

#endif
