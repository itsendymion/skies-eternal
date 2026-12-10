# Task-header views that moved: the battle teardown that never killed its tasks

**Rule:** a view that names every field by its retail offset is still wrong on the host
if a pointer comes before the field. Find such views by computing each struct's
retail offsets (pointers 4 bytes) and its host offsets (pointers 8 bytes), and listing
the fields whose offsets differ, not by reading names.

## Symptom

None on screen. The layout checks of PR #38 had left these views under `known_bugs`,
and PR #40 followed them up.

## Cause

Many task views were written as

```c
u8 pad[8]; Parent *parent; u8 pad_0c[0xc]; u8 flags_18;
```

Every field is named by its retail offset, and on the console that is right: the
parent pointer is 4 bytes, so `pad_0c` starts at +0x0C and the flags sit at +0x18. On
the host the parent pointer is 8 bytes, so `pad_0c` starts at +0x10 and the flags and
state sit at +0x1C and +0x1D. Every field after the pointer is 4 bytes late.

The battle teardown, fn_80009FD8 (state 8 of fn_8000A118), walks every task from the
battle task lbl_80346A98 to the end of the list and sets each one's kill flag. Its view
(`u8 pad0[0x4]; next; u8 pad8[0x10]; flags`) followed the parent pointer at host +0x08
instead of the scheduler's link, and set 0x40 in the priority at host +0x20 instead of
the flags. So the battle's tasks were never killed there. The game-over prompt,
fn_80009874, had the same walk.

## How it was found

A libclang pass laid out each struct twice: once with 4-byte pointers (retail), once
as the host does. It listed the fields at the task header's flag and slot offsets whose
host offset differs. It found 25 such views at once; eleven units were fixed in PR #40.

## What else the pass and its follow-ups found

- fn_801B2310 and fn_801B5C4C, panel creators, wrote their slots over the scheduler's
  words.
- The callers of fn_801C4308 passed arguments in another order than its definition.
- The positional sound-effect family: every decomp unit set the kill flag on slot 0,
  and script command 0xCB compared the wrong field, so it never matched a task. The
  family now shares `src/game/include/sound_emitter.h` (10 new overrides, 5 updated): the
  scalars keep their retail offsets, and the links are host pointers after them.
- The fn_801560FC owner block (the route owner): one block, 27 layouts. Each user had
  compiled its own host layout. The mean position was written at host +0x614 and read
  at +0x5F4, and fn_80152538 overflowed the block. It now shares
  `src/game/include/route_owner.h` under decision 0010's private-payload rule (19 new
  overrides, 8 updated), and fn_80153DC8's work record is allocated at its full size.

## Evidence

An ASan `--fast` run of `tools/routes/opening-second-battle.txt` reached frame 24000,
through both battles and their results screens, with no FATAL and no AddressSanitizer
report. The units, datalayout, prototypes and layoutcheck checks passed: 0 table hits,
all view hits allowlisted.

## Fix

fn_80009FD8 and fn_80009874 now go through `SkiesTask` (task.h): the walk follows
`next_58` (retail +0x04) and sets the kill flag in `flags_18`, with static asserts on
the flags at +0x18 and slot 0 at +0x28. The slots after the header have their own
offset trap: [task-slot-offsets.md](task-slot-offsets.md).
