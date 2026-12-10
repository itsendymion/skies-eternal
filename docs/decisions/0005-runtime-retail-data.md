# 0005: Load retail data from the user's disc at startup

Status: accepted (2026-10-02)

About 3,600 initialized data symbols the game references live in the retail DOL.
Rather than extracting them at build time, the port defines each one on the host and
fills it at startup from the DOL on the user's disc, which aurora exposes through
`DVDGetDOLLocation`.

1. The build generates a manifest from decomp source and config only: a host definition
   of each data symbol plus a layout program (copy bytes, swap 2, 4 or 8, or a pointer
   field).
2. Layouts come from the C type the referencing units declare, then the `data:`
   annotation in `symbols.txt`, then `config/data_layouts.json` for conflicting or
   untyped symbols, each entry citing its evidence.
3. At startup the loader slices each symbol from the DOL by its `symbols.txt` extent,
   swaps scalars by type, and resolves pointer fields to the host address of the
   symbol they point into.
4. A value in a `u32` field that looks like an address stays a retail address, so the
   game faults on its first use and points at the unit that needs an override.

The repository never contains retail bytes, CI builds the whole binary without a disc,
and one build works with any user's copy. Zero-initialized symbols are plain host
definitions from the same manifest. Retail jump tables are compiler output and are not
loaded.

Milestone 2's Phase 1 links against placeholder definitions sized from `symbols.txt`;
the loader and typed layouts arrive in Phase 2.

## Implementation (Phase 2)

Separate host definitions per symbol break a pattern the units rely on: a unit
declares a symbol larger than its `symbols.txt` extent and indexes from one label into
the next (a table the splitter cut in two, a string pool). So the loader works on a
**retail image** instead: one host array covering the whole data address range
(`.ctors` through `.sbss2`, 0x802AC7E0 to 0x8034D4C4, 658,660 bytes), laid out exactly
as on the console.

- `tools/port/datalayout.py` reads every data symbol the compiled units declare with
  libclang, from the transformed mirror a `units-only` configure produces, and writes
  `config/retail_data.json`. A symbol whose declared types all keep retail's layout (no
  pointers, no offsets moved) lives in the image. The image's swap program puts each
  scalar in host byte order, by the owning symbol's type, else its `data:` annotation,
  else the type of a declaration that reaches past its own label.
- Symbols whose types hold pointers (or otherwise change layout) are defined on their
  own, with ops; bytes past the declared type keep their place after it. They keep
  their retail bytes in the image too, unused.
- `tools/port/linkgen.py` defines the image in assembly with each missing image
  symbol as a label at its place (`.alt_entry` on Mach-O, so the linker keeps the
  image one piece; Apple's linker drops `.set` aliases into zerofill sections),
  defines the others, and emits the loader's tables, including every retail function
  the link defines.
- `src/formats/retail_data.c` checks the DOL's SHA-1 against the decomp's
  `config.yml`, copies the data sections into the image, swaps, and fills the other
  symbols. A retail pointer resolves into a symbol laid out on its own (through its
  layout), the image, or a function; anything else keeps its retail value and is
  counted in the log.
- `config/data_layouts.json` overrides the declared types for a symbol, with evidence.
- CI regenerates `config/retail_data.json` and fails if it differs.

Two limits remain. A pointer stored in a field declared as an integer stays a retail
address (point 4 above). A pointer into data whose layout changes but that no unit
declares (reached only through other pointers) lands in the image's retail layout;
those need a curated layout once a unit faults on one.
