# Text functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_801E36A0: open FontData.US and start its read

Unit: `src/matching/fn_801E36A0.c` (decomp)

Game: loads the game's font file at boot (state 0 of the font loader lbl_802F67B4).
In: none.
Out: nothing.
Side effects: changes the DVD directory to "/", opens "FontData.US" and starts an async read of
0x13020 bytes into lbl_80347740 (completion fn_801E370C); sets lbl_80347710 = 1. A failed open is
retried next step.
Confirmed: read from code; the plan names it as the font file's loader and
needs its callback to come later, not inside the call ("Deferred file completion",
docs/milestone-2-plan.md 5.3). Inferred to run at every boot.
