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

**Rules:** as in 0022, a naming commit changes nothing else and passes
`samecode.py --asm` with zero differences; `datalayout.py check`, `layoutcheck.py
check` and `names.py check` pass unchanged. Globals are named one subsystem per commit,
so a rename conflicts with as little of other threads' work as possible. When `main`
moves under a batch, the batch is redone by resetting to `main` and running `apply`
again, never by resolving the rename by hand. On the Mac a batch passes the replay suite
like any move.
