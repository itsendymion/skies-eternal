# Tasks and actors functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_801C6180: spawn a route actor task

Unit: `src/matching/fn_801C6180.c` (decomp+transform: layout)

Game: one of the four ways an actor is spawned: route tasks (ships and objects moving on a route;
callers include fn_800C69CC and fn_801E8CA4, which keeps the task in lbl_80347780).
In: parent, the task to link after; callback, the task's function.
Out: the task (the fn_80226704 result is not null-checked).
Side effects: creates a task with a 0x270-byte actor payload (fn_80226704), sets flag bit 1, points
slot 0 at the payload and fills its defaults (fn_801C610C).
Confirmed: read from code; docs/game/tasks-and-actors.md; the object solve
treats its calls as making actor tasks (PR #59, docs/lessons/layout-transforms-guest-addresses.md).

## fn_80226060: release a task

Unit: `src/matching/fn_80226060.c` (decomp+transform: layout)

Game: how a task is removed: with flag 0x08 (teardown asked) its function runs once more with state
0xFF; it is then marked released. A model file's tasks are killed through it when the file is
unloaded (fn_80109B8C).
In: task.
Out: 1 when the teardown callback ran, else 0 (also 0 for null).
Side effects: writes state 0xFF at +0x19 and calls the task's function; otherwise sets kill flag
0x40; always sets flag 0x10.
Confirmed: read from code; docs/game/tasks-and-actors.md; its local-copy call
`callback = task->callback; callback(task)` was what the object solve first failed to recognise
(PR #59, docs/lessons/layout-transforms-guest-addresses.md); on the stack of the a028ea07.mld unload
(docs/lessons/texture-scroll-slot-after-free.md).
