# 0040: Write the compiler's float constants as numbers

Status: accepted (2026-12-08)

Settles the question [0035](0035-global-names.md) left open. CodeWarrior put every
floating-point constant a function uses in `.sdata2` and loaded it from there, so the
decomp reads `lbl_80348000` where the source said `-1.0f`. The port compiled those as
`extern const f32` globals that the retail data loader fills from the DOL at startup
(decision 0005). About 2,500 such labels were read in about 10,700 places, and the
reader had to look each one up to know it was `0.5f`.

Endymion asked for an example and approved writing them as numbers (2026-12-08). The
values come from the disc, so this is an exception to "no retail data in git", and a
narrow one.

**Decision:**

1. **The compiler's numeric constants are committed as literals.** A label becomes a
   literal only when symbols.txt calls it a 4-byte `data:float` or an 8-byte
   `data:double` in `.sdata2`, every declaration in `src/` declares it a plain float or
   double of that width, and no source writes it, takes its address, indexes it,
   declares it any other way, or reaches it through an array declared at an earlier
   label. Tables, strings, and every other retail datum stay out of git (decision
   0005), and so do `.sdata2` words the decomp types as anything else.
2. **The literal is the label's bits, at the label's type.** `tools/port/floatlits.py
   apply` writes the shortest decimal that rounds to the same bits, with an `f` for a
   float, so a float in a double expression stays a float. A label holding an infinity
   or a NaN would stay a label (there are none in use).
3. **Proven by bits, then by play.** The change alters what the compiler sees, so the
   same-code check cannot prove it. `floatlits.py check --base REV` compares every
   changed source with REV token by token and fails unless each change is a label
   replaced by a literal whose type is the label's and whose bits are the DOL's, or a
   declaration of such labels removed. `floatlits.py fold --base REV` compares the
   compiled code for the two ways a known constant can compute differently from a
   loaded one: a multiply-add of two constants that a fused source (decision 0013) no
   longer fuses, and a float-to-integer conversion the optimiser folds to `poison`
   because its value is out of range. Then the replay suite against main on the Mac
   ([docs/regress.md](../regress.md)). Commits that substitute literals change nothing
   else, and are separate from renames.
4. **Landed by module, re-run rather than merged.** Threads naming functions and globals
   edit the same sources, so each batch is the tool run on current main for one module
   (`floatlits.py apply src/game/field`), not a patch carried across. A label used in
   several modules keeps its declaration in a header until its last use goes.
5. **Kept by hand where needed.** `config/float_literals.json` lists labels kept as
   labels on purpose, each with its reason; `apply` leaves them. `plan --list` prints
   every label left and why.

The retail data loader still fills the `.sdata2` words in its image, by their `data:`
annotations (config/retail_data.json did not change); nothing reads them now.

## The first run (2026-12-08)

Of 2,511 `.sdata2` float and double labels the sources referenced, 2,487 became
literals: 10,708 uses, and 2,506 declarations removed, in 213 files. Every literal
matched the DOL's bits; no function lost a multiply-add (1,733 before and after in the
118 fused sources); no conversion folded out of range. 24 stay labels: 11 the port
already defines as `static const` itself, 4 whose address is taken, 4 declared another
way, 1 inside a declared array, and 4 assigned. Two 8-byte words symbols.txt calls
`data:float` (`lbl_8034C588`, `lbl_8034D320`) are not 4-byte floats and stay labels.
