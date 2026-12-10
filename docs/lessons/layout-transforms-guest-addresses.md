# Generating the guest-address views: the actor record and what hangs off it

**Rules:**

- Tasks of no known family share one set of slots in the analysis, so what one task keeps
  in its slot is seen by every task's reader. Follow slots only per family.
- Recognise the scheduler's call by the shape of the code, through a local copy:
  `callback = task->callback; callback(task);` binds each family's functions to that
  family alone. Without it, every callback receives every kind of task.
- What an actor slot holds is a fact the overrides already established; mine it from
  their `HOST()` casts and keep it as a table, slot by slot, leaving out the slots whose
  overrides disagree.

## What was asked

Decision 0014's second class: the actor payload, the script state and the records they
point to keep the console's layout, with 32-bit guest addresses in their address slots
(decisions 0008 and 0009). About 2,870 records in 1,667 overrides declare such slots as
`GuestPtr` and read them through `HOST()`.

## The object solve

`tools/port/flow.py`'s object solve (`solve_objects`) extends the task solve of the
first class:

- Each call of a task creator makes a task of its caller's family: the four functions
  that spawn a 0x270-byte actor payload (`fn_8009D760`, `fn_800A3ED4`, `fn_8014996C`,
  `fn_801C6180`) make an **actor task**, the rest a plain task. The creator's body is not
  followed; the call itself stores the callback and the parent.
- An address into an actor task's payload (+0x40 on) is an address into its **actor**.
- Reading an actor's slot gives what the slot table says it holds: the script state at
  +0x1D8, another actor at +0x1D0, a **guest record** (a retail-layout record of its own)
  at +0xE4, +0xE8, +0x100, +0x1C8 and others, a **host record** (a task or a record the
  port keeps in its own layout) at +0x1AC, +0x1C4, +0x25C and others.

Three problems came up on the way. Tasks of no family kept one set of
slot cells, so `fn_800A40B0` (copying an effect) read every family's payload from its
plain task's slot and 3,335 views saw every kind at once; the solve now follows slots
only for families. `fn_80226060` (release a task) calls the task's function through a
local copy, `callback = object->callback_00; callback(object)`, which the first pattern
did not recognise, so every callback was bound to every task; the pattern now follows a
local's single assignment. And the scheduler's root `lbl_80311A78` was empty once creator
bodies were no longer followed, so `fn_80226984`, a unit the first class had already
retired, lost its edits; the root is now declared as a list of every task.

## Functions reached only through data

525 functions that take an actor, an actor task or a script state are named nowhere in
the code: the game reaches them through tables of function addresses in its data, which
the analysis cannot read without the disc. The milestone 2 overrides had typed their
parameters, and those types became seeds in `config/object_layouts.json`: the 525, and
25 more parameters the solve does not reach from them, 550 in all. Of the 112 parameters the solve
reached on its own, 108 agreed with the override's type.

## What the generated views changed

The rewrite turns each pointer member of a view of a retail-layout object into a 32-bit
guest address; each read becomes the host pointer (`skies_host_address`) cast back to
the member's type, each store of a pointer stores its guest address, and a test for
null or truth reads the word itself. 1,224 views in 643 units are rewritten, 173 refused
(a view that also sees a task or a host record, a member addressed or stepped, a use
inside a macro). 267 overrides now compile to the same `-O2` IR as their decomp unit
through the transforms and are deleted. The first version wrapped every read, tests for
null included (`skies_host_address(x) != 0`), where the overrides compare the word
itself; reading the word for those tests took the matches from 143 to 267.

Four units compiled as they are changed too. `fn_801E39B4` walks a model's node tree
(reached from the actor's +0xE4 model slot through `fn_801E3874`); `fn_801DF500` and
`fn_801DF600` walk node trees with the same child and next words; `fn_800D6580` compares
two records' positions and links them. Each read its links as 8-byte host pointers where
the records hold 4-byte guest addresses.

## Evidence

- `irmatch.py compare`: 267 more overrides match. The four changed decomp units are not
  reached on the route (lldb breakpoints on all four counted no hits to frame 34,600).
- `opening-pirate-isle.txt`, `--fast`, to frame 34,600: the RNG state is identical to
  main's at every frame, and the captures differ only in the frame with run-to-run GPU
  noise (one pixel at 21,500).
- The same route under ASan to frame 35,000: no report, and the RNG state identical to
  main's release build at every frame.

## The next families: few retire

The script command record (0x34 bytes: 83 seeds from the overrides' parameter types)
and the battle resource entry (0x10 bytes: 131 seeds) went into the object table, with a
rule for 32-bit words the decomp converts to pointers (a script cursor declared `u32` and
cast to `u8 *`). The rewrite now touches 837 units, but only 14 more overrides match.
The rest differ for reasons outside layout: `fn_801F8158` (script command "MV3") retypes
its post words from `void *` to `u32` and declares `fn_800CD0B8` as its definition does;
`fn_80036A38` (battle command 0x0C) keeps the 0x14-byte payload it hands a new task at
retail layout because that task's callback reads it so, a choice of layout for a heap
block, not a fact the code states. Those overrides keep their reasons; a family's yield
has to be measured before it is built.
