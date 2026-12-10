# The ladder crash: actor slots read as 8-byte pointers

**Rule:** the actor payload keeps retail layout (decision 0009), so its address slots
are 4-byte guest addresses. A `void *` read of one takes eight bytes on the host: the
guest address plus the next slot. Sweep the whole class with `layoutcheck.py heap`,
and when the check misses a unit it reaches, test the unit's access shapes one at a
time.

## Symptom

`tools/routes/opening-antonio.txt` crashed as Vyse mounts the ladder on Alfonso's ship,
at about port frame 24895.

## Cause

fn_80113AF0 (the player on a ladder, waiting for the stick) read the motion slot at
the actor's +0xE8 as an 8-byte host pointer. It got the guest address 0x91833428 glued
to the next field. Its twin for the next rung, fn_80113934, had the same bug.

## How it was found, and the sweep

1. The crash named fn_80113AF0's read of +0xE8. The override reads the slot as a
   `GuestPtr` through `HOST()`.
2. **The sweep.** The views check sees laid-out globals only; the actor payload is a
   heap block, so a `void *` read of one of its guest slots crashes only when the code
   runs. A new `heap` check in `tools/port/layoutcheck.py` flags 8-byte pointer and
   moved-field accesses into retail-layout heap objects: the actor, the script state
   and the volume list. It follows them from the overrides' asserted types and typed parameters, the
   dispatch tables, task slot 0, pointer globals such as lbl_80347450, and curated
   seeds under `heap_objects` in `config/layout_checks.json`, each citing its source
   evidence. It found 21 such units at once. It has 6 tests.
3. What it found besides the ladder: 13 more units read actor slots as host pointers,
   and the wide slot moved the fields after it (the selector objects, path lists,
   script state, volume list and others). fn_8019CCB8 wrote its child sprite records
   inside the 0x80-byte task header. fn_8010FA70, fn_80112498 and fn_8011226C read the
   collision volume list's guest words as host pointers.
4. **The dock crash.** fn_80113630 and fn_801117C4 read the collision volume list's
   owner at the list's id field: a crash at address 0x10 as Vyse steps off at the
   dock. This path goes through a second record (the query holder's +0x10 volume list,
   then its +0x04 owner), which the heap check cannot follow: fn_80113630 read that
   owner as a host pointer at +0x08 and got the list's id. Check every "keeps the
   decomp's view" link against the record's real layout.
5. Four known bugs remain, in fn_800C6310's object: its records also stay word-swapped
   in `model_data.c`, so the two need fixing together.

## The macro blind spot

After the sweep, fn_801E5F8C (step an actor's motion frame and texture animation)
still read the actor's +0xE8 and +0x1B0 slots as 8-byte pointers, through raw-offset
macros of the shape `*(T **)((u8 *)obj + off)`:

```c
#define ANIM(obj) (*(T **)((u8 *)(obj) + 0x1B0))
```

The first actor with a texture animation, after Antonio's battle, crashed there. The
heap check reached fn_801E5F8C but recorded no access. The reason: libclang gives
every cursor of a macro expansion the macro's use as its extent. `layoutcheck.py`
found operators by reading the tokens after the left operand, so inside `ANIM(obj)` or
`FLOAT_STATE(obj)` it saw no `*` and no `+`.

Operators now come from the AST (`clang_getCursorBinaryOperatorKind`,
`clang_getCursorUnaryOperatorKind`). That exposed two more units reading actor slots as
8-byte pointers, fn_80156DA0 and fn_80124C68; all three are fixed. Until a check is
known to see them, grep the decomp units for `**)((u8` casts at actor slot offsets.

## Evidence

- The ladder fix and sweep (PR #41): an ASan `--fast` run of `opening-antonio.txt` ran
  to the battle transition into the Antonio fight (frame 28399, run to 28400) with
  exit 0, no FATAL and no AddressSanitizer report. layoutcheck: tables 0, views 19
  allowlisted, heap 4 known; 78 tool tests passed.
- The macro fix (PR #43): the same ASan run to 28400 had no report; layoutcheck reports
  tables 0, views 19 fine, heap 4 known, endian 74 fine, 0 new; 92 tool tests passed.

## Fix

Overrides read each actor slot as a `GuestPtr` through `HOST()`. Add an object's access
paths to `heap_objects` when a crash shows a new one. The same check later missed
fn_80099F28, which reads its actor from task slot 0 at the wrong offset:
[task-slot-offsets.md](task-slot-offsets.md).
