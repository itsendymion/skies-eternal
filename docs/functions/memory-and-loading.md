# Memory and loading functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_80005A44: set the current game heap

Unit: `src/matching/fn_80005A44.c` (decomp)

Game: boot (fn_801DC62C) makes its main heap current with it right after creating it; later
allocations that pass `lbl_80346720` (such as the card menu's resident files, fn_801A47D8) go
to that heap.
In: heap_index.
Out: the previous current heap index.
Side effects: writes the current heap index `lbl_80346720`, which retail treats as volatile.
Confirmed: read from code (src/game/system/fn_801DC62C.c calls it after fn_80005968); the contract is
docs/milestone-2-plan.md 5.4 "Game heap" and The
plan meant to override it with the other heap functions; it compiles from the decomp as is.

## fn_80005B50: allocate zero-filled memory from a game heap

Unit: `src/matching/fn_80005B50.c` (decomp)

Game: the zeroed allocation most game code uses (boot's fixed buffers in fn_801DC62C, the card
menu's resident files in fn_801A47D8, and many more).
In: pool_index (the heap), size.
Out: the block, or null when the heap has no cell that fits.
Side effects: allocates through fn_80005B9C and clears the block with memset.
Confirmed: read from code; docs/milestone-2-plan.md 5.4 "Game heap" lists zeroed allocation
among the allocator's contracts.

## fn_801003F4: unload a field data file by its path's base name

Unit: `src/matching/fn_801003F4.c` (decomp)

Game: script commands unload field model files with it (fn_801FF0F8 unloaded a028ea07.mld at
frame 30937 of opening-pirate-isle.txt).
In: path.
Out: nothing.
Side effects: takes the base name (fn_801CC434, which also rewrites backslashes in the path in
place) and releases its entry (fn_80109A94).
Confirmed: lldb backtrace of the free in a release run (PR #46;
docs/lessons/texture-scroll-slot-after-free.md).

## fn_80109A94: release a field data file by path

Unit: `src/matching/fn_80109A94.c` (decomp)

Game: unloads a loaded field file (from fn_801003F4), or cancels its load if it is still
pending.
In: path (canonicalised to a key and looked up in `lbl_80347460`).
Out: nothing.
Side effects: for a loaded file, tears it down with fn_80109B8C; otherwise cancels the pending
request (fn_801CC0E4), unlinks and frees the node and decrements `lbl_8034745C`.
Confirmed: the a028ea07.mld unload at frame 30937 went through it to fn_80109B8C (PR #46;
docs/lessons/texture-scroll-slot-after-free.md).

## fn_801E1C7C: allocate from the tracked arena

Unit: `src/matching/fn_801E1C7C.c` (decomp)

Game: the allocator for game files and objects in the tracked arena (a scene's model file, the
texture coordinate tables of fn_801E84C0).
In: size (0 becomes 0x20).
Out: the payload pointer.
Side effects: sets lbl_803476E4 around the allocation (tag -1); clears the header word 16 bytes
before the payload. The block's size is the u32 at +0x04 of its own 0x20-byte header.
Confirmed: read from code. A first fix for the freed-model teardown sized
the file from the heap cell header and read 0, because the file is a tracked-arena block
(docs/lessons/texture-scroll-slot-after-free.md, PR #46).

## fn_8022A7F4: restore the resource-cache directory after a soft reset

Unit: `src/matching/fn_8022A7F4.c` (decomp+transform: size_t)

Game: the other half of fn_8022A824: after the static clear, puts the resource cache's
0x204-byte directory back before the game boots again.
In: none. Reads 0x80800000.
Out: nothing.
Side effects: copies 0x204 bytes from 0x80800000 into lbl_803165C8.
Confirmed: read from code; does not run in the port, which restarts the process on a soft
reset (PR #78; docs/lessons-learned.md "A soft reset is main calling boot again, not
OSResetSystem").

## fn_8022A824: save the resource-cache directory across a soft reset

Unit: `src/matching/fn_8022A824.c` (decomp+transform: size_t)

Game: keeps the resource cache's directory through the soft reset after a game over, so the
reboot need not forget what is cached.
In: none. Reads the 0x204-byte directory lbl_803165C8.
Out: nothing.
Side effects: copies it to the fixed main-RAM scratch at 0x80800000, outside the band
fn_801DBBF0 clears.
Confirmed: read from code; retail's boot calls it first on a second pass. It does not run in the
port, which restarts the process instead (PR #78; docs/lessons-learned.md "A soft reset is main
calling boot again, not OSResetSystem"); on the host the raw address would not be mapped
(docs/milestone-2-plan.md "Reporting and halting").
