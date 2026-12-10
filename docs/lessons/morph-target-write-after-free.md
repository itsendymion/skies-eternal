# A morph finish that frees the object it was given (ASan, frame 9246)

**Rule:** when ASan names a write into a freed block, work out which object the block
was from the offset into the poisoned span before suspecting the line's text: the
game heap poisons from the cell header, so a 0x270-byte actor's field +N sits at
span + 0x40 + N (0x20 cell header, 0x20 tracked-arena header). Then check whether the
function was handed a stand-in that it frees itself.

## Symptom

The "Run the game at 120 fps" thread's ASan run of the regress suite's `s35-sail`
replay (Endymion's session 35) stopped at frame 9246, with and without `--fps`:
a 4-byte write into user-poisoned memory (shadow `f7`) at guest 0x81977DB4, in
fn_8015DC8C (`src/game/field/script_targets.c:2285`) <- fn_8020DD1C
(`script_messages.c:3348`) <- DecodeRecords <- fn_80212130 <- fn_80101828. The span was
about 0x2E0 bytes and the write about 0x214 into it. The report was first read as the
flags write on the line above (`morph->flags_00 &= ~4`).

## How it was found

1. Line 2285 on that commit is `object->field_1D4 = 0;`, the last store of the finish
   path. The poison comes from `HEAP_POISON(cell, cell->size)` in fn_80005AD8, so it
   starts at the heap cell. 0x214 = 0x20 (cell header) + 0x20 (tracked-arena header,
   fn_801E184C) + 0x1D4: the write is the object's +0x1D4, and the object is a freed
   0x270-byte actor. The morph state's +0x00 would have been at span + 0x40.
2. Between the object's last earlier access (`blend_1C`) and that store, fn_8015DC8C
   calls the slot-47 hook, frees `morph->target_08` (fn_801E1784) and clears the
   state's tail. The state itself was still live (the reads of `target_08` after the
   hook passed), so the object was freed by the hook or by the target free.
3. The caller, fn_8020DD1C's discovery path (the `hakken%02d.mld` scene for a find),
   calls `fn_8015DC8C(fn_8015F180(fn_8015F1A0(id)))`. fn_8015F180 returns the actor's
   script target (`+0x1D8 -> +0x08`) when there is one, else the actor.
4. That target is the stand-in fn_8015E174 makes when a script starts moving an actor:
   a new 0x270-byte block, a copy of the actor (fn_801E0E4C), so it holds the same
   +0x1D8 script state. Given the target, fn_8015DC8C reads the shared state, finds
   `target_08` is the object itself, copies the target's pose onto itself, frees it,
   then clears +0x1D4 in the freed block.

The decomp's fn_8015DC8C.c, fn_8020DD1C.c and fn_8015F180.c match retail byte for
byte, so this is retail's order.

## Cause

Retail bug: on the discovery path fn_8015DC8C is given the morph target instead of
the actor, and writes into the target after freeing it. On the console the store
lands in a free heap cell, past the free list's header words, and nothing reads it.
The actor itself keeps its own pose and its +0x1D4 (set to 1 by fn_8015E174), and its
state's target is cleared, which is what retail does too.

## Fix

fn_8015DC8C clears the object's +0x1D4 just after the hook and before it frees the
target. When the object is the actor (every other path), nothing between the two
points reads or writes it, so the order makes no difference; when it is the target,
the freed block ends up with the same bytes as on the console. porting rules "Retail
bugs the port must handle" has the same case for fn_8002DD8C ("drop the store, or
free after it").

No other path frees what fn_8015F180 returns: fn_8020DD1C is fn_8015DC8C's only
direct caller (the other finishes in the run below come through a retail table, with
the actor itself), and the callers of fn_8015EBF4 (which frees the script state
itself) pass actors, not lookups.

## Evidence

A macos-asan build of the fix (54b064f) with a temporary log of `object` and
`target_08` in the finish path, on the same replay (card35, pad35, cheat35, `--fast
--save-anywhere --no-encounters --frames 13500`), 2026-11-15:

- It reached 13500 with no ASan report; without the fix the same run stops at 9246.
- The RNG trace for frames 1 to 9246 is byte-identical to the unfixed run's.
- 14 finishes were logged. The one at 9246 had `object=91977be0 target=91977be0`
  (the object is the target), and its +0x1D4 is 0x...977DB4, the address ASan
  flagged. The other 13 had object != target: the actor itself, as on every other path.
