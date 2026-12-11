# 0035: Give the game's globals and record fields names

Status: accepted (2026-12-07)

Extends [0022](0022-function-names.md). Functions have names; the data they work on
does not. Reading the source for the first time, Endymion asked for better names than
`lbl_*`, `field_*` and `value_*` (2026-12-07), and approved the scope "globals and struct
fields" from the survey (the plan "Readable names for the port's data and struct
fields"). Three kinds of name are involved, and each is its own pass:

- **globals** (`lbl_80347450`): 1,729 labels of game state in `.bss`, `.sbss`, `.data`,
  `.sdata` and `.sbss2`, with 36,670 uses; plus 578 read-only tables and strings;
- **record types and fields** (`Fn80179554State`, `field_74`): every function the decomp
  wrote carries its own partial view of each record it touches, so one record has many
  types, none with field names;
- **float constants** (`lbl_8034AFCC` for `0.5f`): 2,608 `.sdata2` labels whose readable
  form is the number itself. Not part of this decision; settled by
  [0040](0040-float-constants-as-literals.md), which writes them as literals.

**Decision:**

1. **Globals go in the same table as functions.** `config/names.json` gets a `data`
   section: retail address to `{"name", "what", "evidence"}`. `what` says in one line
   what the global is; `evidence` says where that is known from (a comment on its
   declaration, a curated layout's evidence, a document under `docs/`, the named
   functions that use it). `tools/port/names.py apply` rewrites the `lbl_<address>`
   token everywhere it rewrites `fn_<address>` (all of `src/`, and the keys and text of
   `config/layout_checks.json` and `config/data_layouts.json`); `check` fails when the
   table and the tree disagree, or when an entry has no `what` or `evidence`.
2. **The same rules as 0022.** A global gets a name only where its evidence says what it
   is; a name restates it. Names are `lower_snake_case`, subject first
   (`field_script_state`, `actor_list_head`), with no `g_` prefix. A global's name is
   unique among the functions' and the globals', and `apply` refuses one that is already
   an identifier in the tree, in aurora's headers or in the C library. A wrong name is
   corrected in the table and applied again.
3. **Some labels keep their address.** `apply` refuses a label that `src/musyx` uses
   (MusyX keeps the decomp's names, 0022) or that a generated source uses (the generator
   would write it back): both would go on saying `lbl_<address>` for the same object
   under a second symbol name. Documents, lessons, the decomp, Dolphin watches, cheat
   files and the tools under `tools/oracle`, `tools/scripting` and `tools/soak` keep
   addresses too; `names.py find lbl_80347450` (or `0x80347450`, or the name) prints
   the name, what it is and the evidence.
4. **The tools work in address names inside and read through the table.** The decomp's
   `symbols.txt`, `config/retail_data.json` and the retail data loader know a global by
   its `lbl_<address>`, and stay that way: naming a global leaves `retail_data.json` as
   it was. `names.label(name)` gives a global's address name, `names.to_addresses(text)`
   turns names into addresses, `names.to_names(text)` the reverse, and
   `names.data_pattern()` matches a data symbol in either form. The tools use them:
   - `linkgen.py` turns every symbol the objects name into its address name, works out
     aliases, layouts and pieces of objects as before, and writes the generated file
     with the names the objects use;
   - `datalayout.py` reads each declaration's name and the curated layouts' keys through
     the table;
   - `layoutcheck.py` does the same for declarations, the allowlist and the heap
     objects' pointer globals, and prints its findings under the names;
   - `aligncheck.py` finds a named global's address through the table;
   - `unify.py` recognises a named global's declaration and definition;
   - `decomp.py`'s `InnerLabels` finds a named piece of an object;
   - `samecode.py` takes its snapshots under address names, so a commit that only names
     globals compares as the same code (it now also leaves out the test programs and
     `extern/`, whose several `main`s it took for conflicting definitions).
5. **Record types and fields: one shared type per record, then names.** A record family
   is two commits. The first merges every per-function view of the record into one type
   in a shared header (after checking that the views agree on every offset they share),
   with the fields keeping their offset names; the second renames the fields the
   evidence explains (`flags_1C` that several views already called flags becomes
   `flags`; a `field_74` is named only when the functions that use it show what it is).
   Shared types are `CamelCase` nouns without an address (`TaskNode`). Field names
   have no table: they exist only in the C source, and the tools that care about
   records (`datalayout.py`, `layoutcheck.py`'s heap objects) go by offset and type.
   Where a merged type changes the type spelling `config/retail_data.json` records for a
   symbol's layout (`"source"`), the regenerated file goes in the same commit; its ops
   do not change.
6. **Two readings of one member share an anonymous union (2026-12-10).** Retail reads
   some members two ways: the battle state's slot byte signed in most functions and
   unsigned in others, a position as a vector here and as three floats there. Casting at
   the use would change the unoptimised code the same-code check compares, so the shared
   type keeps both (`union { signed char slot; unsigned char slot_unsigned; };`,
   `union { Vec3f position; float position_xyz[3]; };`) and a view merges onto the one
   of its own type. `viewmerge.py` and `fieldname.py` take an anonymous union's members
   as the struct's own. A 32-bit member read with the other signedness merges onto the
   one member where `samecode.py --asm` shows the same code. The three-float vector every
   unit declared for itself is one type, `Vec3f` (`vec3f.h`).
7. **Which views are a record is shown by tracing, not by shape.** The battle character
   pass (2026-12-10: 89 views into `BattleState`, 85 into `BattleObject`) followed each
   view back to where the record lives: the character list (`battle_character_tasks`,
   `battle_character_find_by_id`), the task's slot 0, the object's +0x50. A view with a
   use that was not traced was read before merging; one was a grid piece
   (docs/lessons-learned.md, "Working at scale"). `taskviews.py --only` rewrites the
   task views so shown and leaves the other two-member views alone.
8. **A global's record gets its type from the views cast onto it (2026-12-10).**
   `globalviews.py` traces every view a source casts onto a global, onto what it points
   at, or declares it as; `globalmerge.py` builds the shared type
   (`src/game/include/<global>.h`) from what those views declare and merges them. The
   type keeps every declared member, the largest view's size (a function that steps a
   pointer or copies the record depends on it: the first run dropped unused members and
   changed eight functions) and the names the views gave; a member is named for its
   offset only where they gave none or disagree. The first run merged 49 globals' views
   (the player's actor 56, the battle cut record 21, the field script state 12, the live
   camera 10). A merge that changes a symbol's ops in `config/retail_data.json`, or that
   would rename an SDK type (`GXRenderModeObj`), is taken back. The layout tools place an
   anonymous union member as the record's own (libclang gives it no field).
9. **Views that pass a pointer to one another are one record (2026-12-11).**
   `viewflow.py` groups the views by typed pointers: a cast from one view's pointer to
   another's, and one function's parameter or result declared with different views in
   different sources. `familymerge.py` builds or extends the shared type from a group
   (the field actor, `FieldActor`, took 130 more views this way; 55 other groups 221).
   A view whose size differs from the shared type's is left when a pointer to it is
   indexed, stepped or added to, or when it is copied (`viewmerge.py` checks), because
   that code uses the size. A header's existing member names are reserved before any
   new member is named: a new member once took an old one's name and three functions
   read the wrong offset, which only the same-code check showed
   (docs/lessons-learned.md).
10. **A view only one function uses is named for the function (2026-12-11).** The
   decomp named it for the function's address (`Fn80011400Object`); `viewrename.py`
   puts the function's name there (`BattleCharacterUnfadeObject`), for every address
   `config/names.json` names. 5,399 types. It says whose view it is, not what the record
   is; a later merge gives the record its own name.
11. **The decomp's view types take the same names (2026-12-11).** `decomp_names.py`
   renames the view types a decomp source declares for a function's address by the
   rule of point 10, with the functions and globals, so the released decomp reads
   `BattleCharacterUnfadeObject` too (9,539 types at decomp fa7dac7e). The shared
   types of points 5 to 9 are the port's: the decomp keeps one view per function.

**Rules:** as in 0022, a naming commit changes nothing else and passes
`samecode.py --asm` with zero differences; `datalayout.py check`, `layoutcheck.py
check` and `names.py check` pass unchanged. Globals are named one subsystem per commit,
so a rename conflicts with as little of other threads' work as possible. When `main`
moves under a batch, the batch is redone by resetting to `main` and running `apply`
again, never by resolving the rename by hand. On the Mac a batch passes the replay suite
like any move.
