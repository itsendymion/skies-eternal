# A texture-scroll slot outlives its model file (ASan, frame ~30954)

**Rule:** to find who freed the memory an ASan `use-after-poison` names, log every heap
free with its guest address, size and caller in one ASan run, match the poisoned
address against the freed blocks, then land a release run under lldb on that frame and
`bt` the frees there.

## Symptom

The ASan run of `tools/routes/opening-pirate-isle.txt` (with its cheat) stopped at the
scene teardown after the crystal vision, port frame ~30954:
`use-after-poison ... fn_801E85BC.c:74`, called from fn_801E8580 <- fn_801DDCA8 <-
fn_80101158 (field teardown, `fn_801DDCA8(lbl_803474EC)`). The address was 26,046,520
bytes into MEM1 (guest 0x918D7038). The earlier ASan run of the battle route had stopped
at 30950, four frames before this teardown, so it never reached it.

## How it was found

1. Read fn_801DDCA8: it destroys the texture-scroll slot manager lbl_803474EC (slots made
   by fn_801DDAB0, each keyed on a model, holding a coordinate table from fn_801E84C0).
   For every live slot it calls fn_801E8580, which writes the table's texture units
   back into the model's polygon lists, then frees the table.
2. An lldb run with a Python callback on every free (fn_80005AD8) was too slow under ASan
   (no output after 75 minutes). **Replaced** with a temporary `fprintf` in
   fn_80005AD8 (guest address, cell size, return address), enabled by an environment
   variable, in one ASan run through run.py, then reverted.
3. The last free covering 0x918D7038 was at frame 30937: block 0x918D5180, 0x7480 bytes,
   from fn_801E15FC (the tracked-arena free). `atos` on the return address named the
   wrapper only.
4. A release run under lldb, `breakpoint modify -i 30930` on fn_8023E460, then a
   breakpoint on fn_801E15FC with `bt 7`, showed the caller: a script command
   (fn_801FF0F8 -> fn_801003F4) unloading `a028ea07.mld` through fn_80109A94 ->
   fn_80109B8C, which kills the file's tasks (fn_80226060) and frees the file.
5. A first fix sized the file from the heap cell header (`HeapCell.size` 0x20 before the
   block) and did nothing: the file is a tracked-arena block (fn_801E1C7C), whose size is
   the u32 at +0x04 of its own 0x20-byte header (fn_801E15FC.c); the cell read gave 0.

## Evidence

At frame 30952 fn_801DDCA8 reset two slots. Their first run's polygon list pointers were
0x...08CF64 (inside a block still live, freed after the reset) and 0x...0D7028 (inside
the freed file 0x...0D51A0, size 0x7440). After the fix only the first is reset; the
second slot's table was freed and detached at 30937.

## Cause

Retail bug: the file goes before the slot's last user releases it, so the teardown's
reset writes into freed memory, which has no effect on the console.

## Fix

fn_80109B8C frees and detaches (handle_04 = 0) every slot whose coordinate table points
into the file, before it frees the file; fn_801DDCA8 and fn_801DD9AC skip a slot without
a table.
