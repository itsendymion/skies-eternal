# Task slots at retail offsets: slot 0 read at +0x24, slot 1 taken for slot 0

**Rule:** retail task slots start at +0x24 and step by 4; the host keeps slot k at
+0x28 + 8k (task.h). A raw-offset read of retail +0x24 reads the unused word and half
of slot 0, and a view with `u8 pad[0x28]; T *value_28` reads slot 0 where retail means
slot 1. Count slots before you trust an offset, and check what the task's creator
stores where.

## Slot 0 read at retail +0x24 (the cabin, ~31000, and the world map)

**Symptom.** Port frame ~31000 (the cabin after the crystal vision) crashed in
fn_80099F28. The same shape crashed the world map at 34300 (fn_8016B4F0), in
fn_8016C2C0, and at ~34500 in fn_800D1018.

**Cause.** `POINTER_FIELD(task, 0x24)` read eight bytes at +0x24: the unused word plus
the low half of slot 0, which the host keeps at +0x28. fn_80099F28 then read 8-byte
pointers at the actor's +0x100, +0x1C8 and +0xE4 guest slots. fn_800998F4 and
fn_8009A700, the other field-lighting units, had the same reads. fn_8016B4F0 stored the
sprite-group array at raw +0x28, over slot 0's high half, then read slot 0 at +0x24.
fn_800D1018 read the task's actor at raw +0x24; it was handed the script state's task
by a route callback.

**The sweep.** A grep for `+ 0x24)` and `+ 0x28)` on globals and on parameters that
fn_802268E8 or a task creator returns found 25 units: three field-lighting units, 21
HUD-panel and choice-grid units (the world map's altitude, camera-angle and sailing
panels; they now share `src/game/include/panel_task.h`), and fn_800D1018. Every one is fixed.

**Why the heap check missed it.** fn_80099F28 is reached only through a dispatch table,
and it read slot 0 at +0x24 where the `tasks` entries seed +0x28. The check now also
treats a value passed unchanged to a parameter that an override declares as the actor
(here fn_8015E600) as the actor, and gives hits at +0x24 a task-slot hint. Re-scanning
the original decomp sources flags all three lighting units from source alone, with 5
bad slot reads each (the PR's report counts 4-5 bad accesses each).

## Slot 1 taken for slot 0 (the card menu)

**Symptom.** The save menu crashed as it opened: a SIGSEGV in fn_801A18FC, the card
menu's state 0, reading its payload at the task's retail +0x24, half a pointer. It was
found from the macOS crash report, not lldb.

**Cause.** The card menu's 0x270-byte state block lives in task slot 0 (host +0x28) and
keeps retail layout, but the decomp's views declared 8-byte pointers from +0x204 on, so
every later field moved (results at +0x25C were read at +0x264) and writes ran past
the block. It now keeps retail layout with guest addresses in its pointer words
(`src/game/include/card_menu.h`, 41 overrides, decision 0016).

**Wrong turn.** The card menu's display tasks (fn_801A4F30, fn_801A51A8, fn_801A5BE8,
fn_801A5EB4, fn_801A6244) keep a 0x58-byte block in slot 0 (retail +0x24) and their
0x6C-byte panel record in slot 1 (retail +0x28). The helpers fn_801C3618, fn_801C36FC
and fn_801C377C animate that record at +0x40..+0x48, and fn_801A0FD8 sets it at +0x54.
The decomp's views (`u8 pad[0x28]; T *value_28`) put the pointer at host +0x28, which is
slot 0, and so did the first `card_menu.h` macro. Three of the four override batches
used that macro; the fourth found the mistake by checking what the creators store
where. Slot 1 is at host +0x30.

**Evidence.** layoutcheck now follows the payload from all 60 functions that take the
menu task, and finds nothing.

## Evidence for both

The route past Antonio (`tools/routes/opening-pirate-isle.txt` with its cheat) reaches
frame 35000 in release with exit 0 and no FATAL, and under ASan without a report.
