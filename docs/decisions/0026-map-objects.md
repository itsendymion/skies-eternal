# 0026: Map object lists as Lua, extracted from the player's disc and matched by fingerprint

Status: accepted (2026-11-18)

Endymion asked on 2026-11-18 to open up all of the game's data formats for modding ("let's
do all of them"). This one covers the object lists inside field model
files (`.mld`), which place every NPC, chest, door, trigger, effect and prop. Roaming
enemies, sky traffic and a chest randomizer all start from them. It follows decision
0023's conventions: Lua 5.4 in the same sandbox, named constants instead of quoted
strings, data extracted from the player's own disc, no retail bytes in git.

**Decision:**

1. **One exact layout, or nothing.** Every one of the disc's 1,480 model files with an
   object list ("NMLD") lays its section out the same way: the header, the 0x68-byte
   records, then record by record its links, reveals, parameters, models, ground and
   motions lists and its texture list, padded to 0x20 bytes with "GAP ".
   `src/formats/map_objects.c` reads only that layout and writes it back byte for byte,
   so a round trip is a proof that nothing was missed. A section laid out any other way
   is refused, not half read.
2. **Kinds are constants from one table.** A record's name picks its handler in the
   route object table `lbl_802E2888` (185 entries, 184 names: `eff_man` is there twice).
   `config/map_objects.json` names every entry with its handler and a summary, plus the
   names the disc uses that are not in the table. `tools/scripting/map_objects.py`
   generates the header the converter reads and the reference
   [docs/modding/map-objects.md](../modding/map-objects.md); `check` runs in
   `tools/checks.sh`. A map file writes `kinds.<name>`, a strict constant, and
   `--extract-maps` compares every table entry with the JSON before it writes anything.
3. **Parameters are named only with evidence.** A parameter gets a name when a function
   is seen reading it (each `doc` says which). The rest stay `p<index>`. The reader takes
   either, so a file written before a parameter got its name still loads.
4. **Words are exact.** An integer is the word as it is; a float is written so that it
   reads back to the same 32 bits; NaNs and other odd floats are written as hex words.
   The command streams four kinds read are written as commands, and anything after
   their end marker is kept.
5. **A file is found by the fingerprint of its section, not by its path.** The loader
   fingerprints each model file as it is relocated, while still in disc byte order, so
   it needs no file names and cannot apply a file to the wrong map.
6. **Edits play through a block of their own.** The section cannot grow in place (the
   chunk area follows it), so the edited records and lists are written, as the
   relocation would have left them, into a separate tracked-arena block when the field
   publishes the file, and the file's header points at them. The block is freed with the
   file. Model, ground and motion items must name chunks the disc's objects already name
   in the same list, because those are prepared (registered, bound) at load; the loader
   reuses them and refuses anything else.
7. **Behind an option.** Without `--map-objects` the hooks return at once and nothing
   changes. A map file identical to the disc changes nothing either.

**Not covered yet:** battle, title and menu model files (they keep the disc's objects),
what a chest holds (not in the object list), and most kinds' own parameters, which are
named as they are worked out.
