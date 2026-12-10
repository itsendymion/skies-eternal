# 0022: Give the game's functions names

Status: accepted (2026-11-16)

After the restructure ([0021](0021-restructure-into-modules.md)) the sources have
names and every function has a marker saying what it does, but the functions are still
called by retail address (`fn_800E88FC`). Endymion asked for real names once widescreen,
120 fps and lip sync had landed (2026-11-15, started 2026-11-16).

**Decision:**

1. `config/names.json` is the one table, retail address to name.
   `tools/port/names.py apply` renames a function everywhere code uses it (all of
   `src/`, and the function keys in `config/layout_checks.json` and
   `config/data_layouts.json`). `check` (in `tools/checks.sh`) fails when the table and
   the tree disagree.
2. A function gets a name only where it is understood: its marker has a description.
   The name restates that description (0021: nothing is named on a guess). A function
   with a bare marker stays `fn_<address>` until somebody works it out. A name that
   turns out wrong is corrected in the table and applied again.
3. Names are `lower_snake_case`, subject first, then what is done:
   `heap_allocate_zeroed`, `task_create_after_parent`. The subject is usually the
   source's (the heap, a task, the level-up panel). The game's functions share one
   namespace with the host code, aurora and the C library, so `apply` refuses a name
   that is already an identifier in the tree, in aurora's headers or in the C library,
   and `check --reserved <file>` checks the host's library symbols on the Mac.
4. The retail address stays the way to find a function: the marker above each
   definition keeps it (`/* --- 0x800E88FC: ... --- */`), and
   `tools/port/names.py find fn_800E88FC` (or `0x800E88FC`, or a name) prints the name
   and where it is defined. Documents, lessons, the decomp and its notes, the cheat and
   watch files, `config/module_ranges.json`, `config/platform_symbols.json` and
   `config/bridge.json` keep the address names they were written with.
5. Not renamed: MusyX (`src/musyx`, left in its own shape), the SDK functions the
   bridge provides, data labels (`lbl_`), and types named after an address
   (`Fn800E88FCState`). Each can be its own pass.

**What reads the table besides `names.py`:** `linkgen.py` (the table that turns a guest
function address into a host function is built from the decomp's `symbols.txt`; a named
function is its `fn_<address>` there, or the game's function-pointer tables would lose
it), `prototypes.py` (a named function is still checked against its definition), and
`samecode.py` (snapshots are taken under address names, so a commit that only renames
compares as the same code).

**Rules:** a commit that names functions changes nothing else and passes
`samecode.py --asm` with zero differences. On the Mac it passes the replay suite like
any move.
