# The first ship battle: one family at a time, in the order the battle reaches them

**Rule:** a new gameplay system brings a family of units that never ran on the host,
and each family can be host-shaped over a retail-shaped block. Replay into the system
and fix the fault in front of you, but when a fault is a layout disagreement, find every
unit that reads the same block and settle its one layout before moving on. Then play the
system through a full round (here, a whole turn with cannon fire), not just its start
screen: the turn reached four more families the menu never touched.

Endymion reached the Blackbeard (Baltor) ship battle on 2026-10-09 and the port crashed
as it started. His save #01 plus his recorded presses (`pad7.txt` from frame 30844,
shifted to the load) reproduced it; a scratch script rebuilt, replayed with
`--replay-pad`, captured frames and printed the new crash report's stack each time.

## Into the battle (commit "one host layout for the ship task's work block")

- **fn_8012910C, actor 1.** The scene camera's 0x70-byte record (slot 0 of task
  lbl_803472A0, made by fn_8012A634) keeps its retail layout: anchor at +0, actor at +4
  (guest addresses), mode at +8. The decomp declared two 8-byte pointers, so setting
  the mode to 1 wrote into the actor's high half and the camera dereferenced actor 1
  (fault at 0x29).
- **fn_8014B6F8, two guest addresses as one pointer** (`0x91B4256091B424F0`). The ship
  task's work block (fn_8014E0E4, "shp") is host-shaped: its owner and route controller
  are host pointers, so every field from retail +0x2C sits 0xC later
  (`src/game/include/ship_work.h`, `SHIP_WORK_SHIFT`). Five readers used retail offsets.
- **fn_8014ED2C, fn_8014E0B0:** the actor's work slot (+0x23C) and script state (+0x1D8)
  are guest addresses.
- **fn_80131630, fn_801316B4:** read the panel task's slot 0 at raw +0x24
  (task-slot-offsets.md).

## No weapons, then greyed-out cannons

- **The ship presets lbl_802D6740** (five 0x64-byte records) were declared `u8[]` by
  every unit except fn_8021ADA0, so the loader swapped only its two words. The weapon
  ids at +0x30 read 0x9001 for 0x0190, fn_8021BAEC skipped them as out of range (it writes
  nothing for such an id), and Little Jack's weapon slots (lbl_8030B7F4 + 0x1568 + 0x18)
  kept the -1 they held from earlier initialisation. Curated in
  `config/data_layouts.json`. A save made under the bug keeps the -1 slots; a one-off
  cheat writes preset 1's ids back.
- **The battle menu record lbl_80306738** (0x20 bytes) had a host layout, its task
  pointer at +0x0C widened to 8 bytes, which moved the s16 spirit at +0x16 to +0x1E.
  The command handlers (fn_8013AD9C, fn_80138E80, ...) read it at retail offsets, so the
  weapon menu saw 0 spirit and greyed every cannon. Retail layout now, the task a guest
  address; fn_80142F18's host-layout clear was deleted, since the decomp's byte view is
  right again.
- Not a bug: the crew starts with 2 spirit and a cannon costs 4, so a real first turn
  needs Focus. The replay captured "2/25" and greyed cannons after the fix too; that is
  the game.

## The first turn

- **fn_8015A780 tore the crew table's task pointer.** lbl_80308EF8 (eight crew entries:
  a host task pointer, then retail words) is host-shaped and the units that declare it
  agree. fn_8015A780 stores the status flags as a halfword at retail +0x04, which on the
  host is bytes 4..5 of the task pointer: flags 0 turned `0x00000071927424E0` into
  `0x927424E0`, and the next lookup (fn_80129D40) faulted at 0x92742508. The fault
  address minus the field offset (+0x28, slot 0) gave the torn pointer. Two more
  readers of a looked-up entry used retail offsets: fn_8015C4D8 (the command index at
  +0x10) and fn_80147EAC (the value at +0x08). `src/game/include/crew_entry.h` names the host
  entry.
- **fn_80150EF8 read a host pointer as an s32.** The auto-camera table lbl_80346FB0
  holds the basic-camera pool at +0x00 as a host pointer (fn_8014FDFC); the unit read
  `state[0]` and cast it, sign-extended (fault at 0xffffffffd47bfd54).
- **fn_801213F0 and fn_8012239C took the aux block for a host struct.** The ship actor's
  aux block (+0x1E4, 0x88 bytes) keeps its retail words (fn_8014BD90): partner task at
  +0x10 (a guest address), 0x1C-byte records from +0x14, an anchor at +0x68. The two
  cannon-effect setups declared an 8-byte pointer at +0x10, reading the partner and the
  first record's word as one pointer and the anchor at +0x6C. The node came back null
  (fault at 0x1C8, the node's record slot).

After these, the replay fires the main cannons, plays the turn (the enemy's hits, the
damage numbers) and reaches Drachma's tutorial about the "C!" column without a crash.

## The HP that counts

The first easy ship battles held the hulls (+0x18 of the side records fn_8014419C
moves), and Little Jack's HP still fell to 0 at frame 16,750 and stayed there. A
watchpoint (the Xcode-beta lldb; the Command Line Tools lldb crashed at `target create`)
on the party hull, conditioned on 0, stopped in fn_80159F28: it clears the hull when the
ship's crew entry value reaches 0. That value, not the hull, is the ship's HP: logging
the crew entries every 250 frames showed the party's falling 10000, 8280, 7320, 3480,
600, 0 while the hull stayed full. The cheat now holds the crew entries, and the replay
plays the whole battle (three phases) to Baltor's "Blast! You w..." and the world map.

## An effect number read in the disc's byte order

A longer battle, with `--invincible` holding only the party (so the Blackbeard isn't
sunk in the first turn), crashed at about frame 11,000 in fn_80153790 with a fault at
0x9: the effect number was 1546321920, 0x5C2B0000, which is 11100 with its bytes
reversed, so `(number - 10000) / 100` indexed lbl_802E6608 far past its end and read a
null entry's +0x09. Two watchpoints on the ship record's `handle_1C` (the Xcode-beta
lldb, conditioned on the swapped value) never fired: the number never passed through
the record. It came from fn_801532F0, which reads word 0 of an "smode" record through
`lbl_802E6A40`. The 73 records of 0x14 bytes at 0x802E6054..0x802E6607 are reached only
through four pointer tables (lbl_802E6608, lbl_802E6A40, lbl_802E6ACC, lbl_802E6AB0),
so no unit declares them and datalayout.py gave them no swap program: every word and
halfword in them stayed big-endian. They are curated in `config/data_layouts.json`
(s32 effect number at +0x00, s16 at +0x0C, bytes elsewhere), and fn_80153790 returns 0
for a null entry before retail's early read. The battle then played to
the end under `--invincible`: three phases, the Blackbeard sinking, the results screen
and the cabin scene.

## A camera motion left in the disc's byte order

Endymion saw the battle "frequently rendering from inside one of the ships". The
battle's scripted camera (fn_8012910C, state 2) samples a Ninja NCAM camera motion
through fn_801E7654 and places the eye and target from it. The model converter
(`src/formats/model_data.c`) converted NJCM, NJTL, NMDM and NSSM chunks and only warned
on others, so the NCAM chunk kept the disc's byte order: its header {node data, u32
frame count, u16 channels, u16 flags} gave a frame count of 0xF4010000 instead of 500,
the phase never moved off the last key, and the sampled eye sat inside a hull. A
temporary log of the sampled eye and target against the anchor actor showed it; the
converter now swaps the header and the motion's data words. Compared with Dolphin from
Endymion's card (frames 8,500 to 9,600), the camera matched (mean pixel difference 1.9
to 2.2).

## Little Jack at twice its place

The same comparison showed the menu without Little Jack: Dolphin draws it small in
front of the island, the port drew only the island. Dolphin's player actor
(`*lbl_80347450`) was at (150, 25, 0) with heading 0xFFE0; the port's was at
(300, 50, 0) with 0xC015, from the battle's first frame (6,654). A log in fn_80157EA8
showed the route samples were right (150, 25, then z stepping by 2.3). An lldb
watchpoint on the actor's x (set from a breakpoint on fn_8014E0E4 for the id 0 actor)
caught fn_80157684 copying 300 from the lane table, and a second one on the table's
first sample caught fn_80157948 writing 150 and then 300 in the same call, with a
count of 0. With count 0, the lead-in loop extrapolates from entry 120 toward an
unwritten entry 121 (zero), so entry 119 becomes 2 × 150, and the lead-out loop copies
entry 119 over entry 120.

The count comes from fn_8015635C: `entry->first` of the selected route's entries. Those
are 0x58-byte records of words (fn_80148BE8 allocates them, fn_80129BD4 and fn_80129DD0
read +0x04 as the duration and +0x08 as the start frame), but the decomp declared
`first` and `second` as `void *`, which on the host sit at +0x08 and +0x10 with a
0x68-byte stride. The override now declares them as s32 at a 0x58-byte stride, and
`config/layout_checks.json` lists the records as a heap object. With it, the menu
matches Dolphin (mean pixel difference 1.9 to 2.0 over 12 frames), the ships hold
their lanes during the turns, and the battle still plays to the end under
`--invincible`.

## A black frame before the shatter

Endymion saw a flash of black "with a bit of white" just before the screen shatters into
the Blackbeard battle (2026-10-11). Capturing every frame from 6,555 to 6,600 of
`drive.txt` found it: frame 6,571 was black over the top half, with a white block over
the left 80 % of the bottom half; frame 6,572 already showed the shatter's grid. Every
frame Dolphin drew from 6,569 to 6,573 showed the cabin, so the port alone has it.
(The card the replay starts from has to be the one it was recorded with: the play
card had gained Endymion's Valua saves, and the replay then went into the save menu.
A copy is kept as the scratchpad's `card-drive-base`.)

Tracing GX calls under lldb by the port's presented-frame counter (`frames_presented`
in `src/host/vi.c`, read from Python breakpoint callbacks, since the GXCopyDisp
count drifts from it) showed one extra copy on that frame. After the frame was drawn
and copied for display (fn_802AB608, fn_802AB460), fn_80101828, the field mode's state
machine, saw the encounter (fn_800C1C24 > 0) and called fn_80226D14, which copies the
640 x 480 frame into the 1024 x 512 capture texture the shatter draws, with the copy's
clear. Nothing is drawn over the frame after that but an almost transparent fade quad
(alpha 8, fn_801CB8E0). The port presents the EFB as it stands at the end of the frame,
so it showed the cleared EFB. The white block is probably from aurora's offscreen pass
for a copy smaller than its destination (`src/sdk/gx_copy.cpp`), which runs after
the clear; that was not traced further. Clearing only the depth (colour and alpha updates off around
the copy) still flashed; only a copy without the clear did not.

The two battle starts in fn_80101828 now call `skies_capture_frame_kept`
(src/engine/graphics/fn_80226D14.c), the same capture without the clear; every other caller
draws the captured frame over the screen in the same frame, so it keeps the clear.
Frames 6,570 to 6,572 now match Dolphin's 6,571 to 6,573 (mean pixel difference 3.3,
4.9 and 7.5; the port starts the shatter one frame before Dolphin), and the shatter
plays as before. Encounters in fn_80101828's field frame start through the same call,
so they probably had the same flash.

Why Dolphin shows the frame as drawn is not settled: retail clears the EFB there too
(the colour update was on, the clear colour black), and GXCopyDisp then copies it to
the same XFB address fn_802AB608 copied the drawn frame to. The fix follows Dolphin.

The shatter itself still differs: Dolphin breaks the frame into triangles, the port
into squares with visible grid lines.

## How the replay was driven

The A-tap-every-30-frames tail that got through the dialogue doesn't drive the ship
menu: A on a greyed cannon does nothing, and Down on the command ring rotates it
(Attack, Magic, Focus) instead of moving a list. One crew's selection: A opens the
weapon list at its first entry, Down moves to the next, A picks it. The ring remembers
each crew member's last command. `--easy-battles` now keeps the crew's spirit full in
ship battles, which made the cannons selectable for testing.
