# 0007: Boot first, then make the game code the port's own

Status: accepted (2026-10-02)

The decomp's shape is a matching artifact: one file per function named by address,
each declaring its own partial structs. Milestone 2 compiles it unchanged, through
transforms (0004) and overrides, because the running game is the only practical check
that later changes preserve behaviour.

Once the title screen boots:

1. **Import once.** Copy the game and engine sources from the pinned decomp commit into
   this repo, with their overrides and transforms applied, as the port's own code. The
   submodule stays as the reference. skiesrebuilt-direct is never modified.
2. **Restructure module by module.** Merge function files into subsystem modules with
   shared headers, real names and single struct definitions, using decompiled source
   and porting rules as the specification.
3. **Check every step against the running game.** Compare boot-to-title screenshots and
   frame traces of key state before and after each module moves.
4. **Re-architect at the GameCube seams.** Asset loading, rendering, audio, input and
   saves already sit behind the port's own layers; new designs land there first.

Milestone 3 plans the import and its tooling.
