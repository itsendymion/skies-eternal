# 0025: The game's data tables as Lua, every field named, applied before the data loads

Status: accepted (2026-11-18)

Endymion asked on 2026-11-18 to open up every game data format ("let's do all of them").
The tables in the executable came first: items, weapons, armor, accessories, spells,
S-moves, enemy moves, shops, crew, discoveries, the party's ships and enemy ships, plus
the growth tables in `battle/first.lmt`. `config/retail_data.json` already had their byte
layouts for the swap program, but almost no field had a name. This follows decision 0023
(Lua 5.4, constants never strings, made from the player's own disc).

**Decision:**

1. **One schema names every byte.** `config/game_tables.json` lists 25 tables. Each
   field has an offset, a type (u8 to s32, f32, text of a size, a retail address, or a
   struct), and an optional count, enum, flag set or reference. Each field cites the code
   that reads it, or says what the disc's values show. A field nobody has traced is
   called `value_XX` after its offset and still round-trips. `tools/tables/tables.py`
   checks the schema: every byte of every record belongs to exactly one field, and each
   table starts at its symbol and ends inside it in the decomp's `symbols.txt`. It
   generates `src/features/tables/tables_generated.h`, which is the only thing the codec
   reads, and the reference `docs/modding/tables.md`. `tools/checks.sh` runs the check.
2. **Constants, never strings.** Members, elements, statuses, equipment stats, ship
   slots and the who-can-equip bits are enums and flag sets in the schema
   (`member.vyse`, `stat.attack`, `who.aika | who.fina`). The names of records come from
   the player's disc at extraction (`items.cutlass`, `moves.rock_toss`, `crew.don`), with
   the same rule as the enemy scripts, so both write the same `spells` and `moves`.
   Strict tables make a misspelt name an error when the file loads. The scripting
   runtime's load-time check now covers every strict table a state has, not only
   `moves` and `spells`.
3. **Files are patches.** A file returns `{ <table> = { [key] = { field = value } } }`.
   A record or field it leaves out keeps the disc's value, and an array it gives is
   written whole (the empty entries at its end restored). So the extracted folder is a
   complete, editable copy, and a mod can be one line.
4. **Exactness by scrambling.** `--verify-tables` (and `--extract-tables` after
   writing) flips every byte of every record that the files carry, applies the files,
   and requires the disc's bytes back. Padding is written only when it is not zero.
   Floats are written in the shortest decimal form that reads back to the same bits;
   NaNs and infinities as `{ bits = 0x... }`. The unit tests (`tests/tables`) do this
   on made-up random records for every table, and test patches and errors.
5. **Applied where the disc is read.** `--tables <dir>` loads `<dir>/retail/tables`
   before the retail data loader runs. The executable's changed tables are written into
   the loader's copy of the DOL, so the swap program and the host layouts see them as
   if the disc held them. The growth tables are written into `growth_tables_load`'s copy
   of `first.lmt` before it converts it to host order. Nothing else in the game changes.
6. **No retail data in git.** The schema and the generated files hold layouts only.
   Extracted tables and names live in the player's folder; tests use made-up records.

**Not yet:** a mods folder and load order (shared with the enemy scripts' step 5);
following a shop's or a discovery's title pointer to edit the text itself (pointers are
kept as numbers); the enemy records inside battle files, which the enemy scripts'
step 4 owns.
