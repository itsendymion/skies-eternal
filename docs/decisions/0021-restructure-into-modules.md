# 0021: Restructure the decomp units into modules

Status: accepted (2026-11-14)

The port builds 6,100 one-function decomp units three ways (as is, through transforms,
or from a hand override), each unit with its own partial structs and prototypes. About
halfway through the story, with base building the only game system still to uncover,
Endymion asked whether deep features (widescreen, 120 fps, lip sync) should land on that
shape. They should not: each cuts through game code and would be redone afterwards.

**Decision:** carry out [decision 0007](0007-own-the-game-code-after-boot.md) as laid
out in [docs/architecture-plan.md](../architecture-plan.md):

1. Groundwork that moves no game code: a generated module map (`config/modules.json`),
   a same-code check over the whole tree, a replay suite on the Mac, the host code split
   by job, and an options table, named hooks and a game-state interface for add-ons.
2. Import every built unit into this repository in one commit, as the build compiles it
   today, proven by identical per-function code. The override and transform pipeline
   retires. The decomp stays pinned and read-only, as the reference.
3. Consolidate module by module, engine first: files that follow the original source
   files, one header per module, names where a function is understood.
4. Redesign at the seams afterwards, each redesign with its own decision record.

Endymion chose the import all at once over module by module, and to start now alongside
the playthrough (2026-11-14).

**Rules:** a commit either moves code or changes behaviour, never both. A pure move
must compile to the same per-function code. Nothing is named on a guess. Retail
addresses stay findable (in comments and in `modules.json`). Generated files stay
identical across machines.

**Consequences:** flag-gated add-ons can keep landing. Widescreen waits for
engine/render, engine/draw2d and game/menus; 120 fps for engine/task and engine/render;
lip sync for engine/text and the field dialogue code. After the import, a decomp pin
bump no longer flows into the build; upstream changes are carried over by hand.
