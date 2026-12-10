# 0014: Derive mechanical layout changes and disc conversions from tables

Status: accepted (2026-10-05), for the start of milestone 3

## Context

The port has 2516 overrides, each a full copy of a decomp unit with host changes. By
their README rows, most of the changes are mechanical and follow from a few layout
decisions:

| Change | Overrides |
| --- | --- |
| a pointer slot of a retail-layout record read through `HOST()` / stored through `GUEST()` (decisions 0008-0012) | ~1400 |
| the battle object's state at host +0x50 (decision 0010) | ~200 |
| task slot 0 at host +0x28, slot k at +0x28 + 8k (decision 0009) | ~190 |
| an allocation sized for 32-bit pointers given the host size | ~125 |
| retail bugs, asm written from C, byte order, prototypes | the rest |

A copy per unit is expensive to keep:
- An improvement to the decomp unit never reaches its copy.
- The same rule is applied by hand hundreds of times, so units drift. Views of one
  object disagree, a field is missed, a stride stays retail.
- Review and regeneration cost grows with every family. The menus alone took about
  300 overrides.

The disc converters have the same shape. `model_data.c`, `script_data.c`,
`battle_data.c` and the others each walk a format in hand-written code. Only
`battle_files.c` describes its 110 payload kinds as layout strings (`"4h3w6h..."`)
for one generic swapper. Its harness checks those strings against every file on the
disc.

## Proposal

**1. Object layouts as data.** `config/object_layouts.json` would describe each
shared object the decisions settle:
- the task header and its slots;
- the actor payload and script state;
- the battle member, globals, object and state;
- the menu payload and screen table;
- the others as they come.

Each entry gives the object's retail fields, which of them are guest addresses, and
how units reach it: a global label, a task slot, a parameter of a known function, or
another object's field. The libclang surveys used for the battle and menu families
(views by access path, retail vs host offsets) become a tool that maps each unit's
struct views to these objects.

**2. A layout transform.** A rule in `tools/port/transforms.py` would rewrite a unit's
views of a known object before compiling:
- pointer members at retail guest-address offsets become `GuestPtr`;
- each read through such a member becomes `HOST()` and each store becomes `GUEST()`,
  using libclang's member-reference extents;
- raw `+0x24` slot reads become SkiesTask slots;
- constant allocation sizes of a known object become `sizeof`.

A unit whose only changes are these would need no override.

**3. Declarative converters.** Each disc format would be described as layout tables:
- records, their field widths and the reader units that are the evidence;
- the walk from one record to the next (counts, offsets, terminators).

One engine would swap and check every format. The format documentation would be
generated from the same tables, and one harness would run every extracted file
through them.

## Migration

- Adopt it family by family, starting with the largest mechanical one: the actor
  payload and script state.
- For each unit, build both the override and the transformed unit, and compare their
  LLVM IR after normalising names. Delete the override when they match. Keep it when
  they differ for a non-mechanical reason, with that reason in its README row.
- Migrate a converter to tables only with its harness run over the whole disc,
  before and after.
- Overrides stay the mechanism for everything else: retail bugs, asm-owned units and
  behaviour changes.

## Risks

- **Mis-identifying a view's object.** Views are per-unit typedefs, so an access path
  can be ambiguous. The tool must refuse to guess and report such a view for a hand
  override.
- **Transform complexity.** Rewriting uses, not just declarations, needs exact
  source extents. Today's transforms are line- and token-level.
- **Two mechanisms during migration.** The IR comparison is what keeps them in
  agreement.

## Decision

Adopted on 2026-10-05. The migration is the first work of the next milestone,
before more of the game is ported by hand overrides. Until then, milestone 2 keeps
writing overrides as before, and the surveys and layout headers it produces are the
migration's input.

## Implementation (milestone 3)

Milestone 3 builds it in three tools, one override class per pull request (plan
section 4):

- **`tools/port/flow.py` finds a view's object from the code.** It parses every
  compiled and overridden unit's decomp source with libclang and turns each function
  into inclusion constraints over retail offsets (copies, loads, stores, calls, calls
  through function pointers). A full points-to solve joins everything: a task read at
  an unknown offset hands every reader every task's contents, and from there every
  generic routine, so 25,000 variables pointed at the same 200 objects. The solve the
  transforms use follows kinds instead. A task creator's allocation (the `creators` in
  `config/object_layouts.json`) is a task, and a load from a task yields only what the
  task layout says the field holds: the callback at +0x00 is a function, the next and
  parent links are tasks. Labels keep their cells, so a task stored in
  `lbl_80309700[k]` is a task when read back. A call through a function pointer binds
  every function it can reach, so a callback's first parameter is a task because the
  scheduler calls it with one. That solve takes 2 seconds and reaches 316 callbacks
  from 5 creators.
- **`tools/port/layouts.py` writes the edits.** For each record type a unit uses only
  to view a task at offset 0, it grows, shrinks or inserts the pads before each named
  member so the member sits at its host offset (`src/game/include/task.h`). It refuses a view
  it cannot place (a member the header moves out of order, a slot declared as a 4-byte
  integer, a record that also views something else) and says why. The edits go to
  `config/layout_edits.json` with digests of the unit's source and of the text the
  other transforms leave; the `layout` rule applies them last, so the build needs no
  libclang, and the configuration checks fail when the file is stale.
- **`tools/port/irmatch.py` decides what retires.** It compiles each override, and its
  decomp unit through every transform, to `-O2` LLVM IR and compares them with value,
  block and struct names normalised. Only identical IR retires an override. Identical
  arm64 instructions are not enough: a unit forwarding an `int` where the override
  forwards a pointer compiles to the same arm64 code and not to the same x64 code
  (22 overrides are in that state, reported as `same-arm64-code`). The override is
  compared with the `widen` and `prototype` rules applied to its declarations, the
  conventions every generated unit follows.

A retirement PR also runs every route under `--fast` on main's build and its own, and
compares the RNG state at every frame (`--trace-rng`) and captures every 500 frames.

The second class, guest addresses, uses the same three tools with an object table:

- **`config/object_layouts.json` describes the objects.** The task's creators and its
  families (which callers make an actor task, whose payload is the 0x270-byte actor), the
  scheduler's root as a list of every task, and for the actor and the script state what
  each address slot holds: another object, a `guest record` (retail layout) or a
  `host record` (left alone). The slot table comes from the milestone 2 overrides' HOST()
  casts; slots whose overrides disagree are left out. Its `seeds` give the kind of a
  parameter of the 550 functions the solve cannot reach, 525 of them only through
  function tables in the game's data, from the override that typed it.
- **`solve_objects` replaces the kind solve.** Tasks are split by family, the
  scheduler's `task->callback(task)` binds each family's callbacks to that family only,
  and a load from an object yields what its table says.
- **The rewrite is uniform for every retail-layout object.** A view's pointer members
  become 32-bit guest addresses; reads go through `skies_host_address`, pointer stores
  through `skies_guest_address` (both declared in the prelude), and tests for null or
  truth read the word itself. A view that sees a task or host record as well, or whose
  member is addressed, stepped or used inside a macro, is refused.

Later families add an object each: the script command record (0x34 bytes, its cursor at
+0x1C and the posted object at +0x30) and the battle resource entry (0x10 bytes, its
params at +0x0C), seeded from the overrides' parameter types. A 32-bit word of a
retail-layout record that the decomp converts to a pointer is read through
`skies_host_address`, and a pointer stored into one through `skies_guest_address`.
These families retire few overrides each: most of their overrides also retype words and
prototypes by hand (a `void *` the decomp uses to carry an integer), which the
transforms do not infer.

The converters share one engine, `src/host/disc_layout.c`: a format is tables of
records (where each table starts, how many records, their stride, each record's fields
and the tables inside it), and the engine checks that every record fits before it swaps
anything. The archive (`.mll`) and font converters are tables now, and the battle files'
command layouts use the engine's field strings. The model, script and MusyX converters
stay code: they follow control flow or chained structures that a table cannot state
(the script converter decodes every instruction reached from an entry), and the sprite
file is words throughout. `--check-converters <report>` runs every converter over every
file of its format on the disc (21,000 conversions in about 15 seconds) and writes a
hash per conversion; a converter change must leave the report identical.
