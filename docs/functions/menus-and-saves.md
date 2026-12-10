# Menus and saves functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_800FF7A0: apply the saved pose (script command 0x9C)

Unit: `src/matching/fn_800FF7A0.c` (decomp+transform: layout)

Game: after a save is loaded, puts the player at the pose the save recorded, but only in
scenes whose script runs command 0x9C (fn_801FED04 calls it); elsewhere the script places
him, so a save on Alfonso's lower balcony loads in the ship's red save room, as in Dolphin.
In: none; the player actor lbl_80347450; the saved poses lbl_8030A77C (positions) and
lbl_8030A764 (rotations), their valid flags lbl_803474B0[0..1], lbl_80347464.
Out: nothing.
Side effects: writes the player's position (+0x38), rotation (+0x44) and collision state
mesh selector (+0x1B8's +0x2A, others -1).
Confirmed: calling it once the player had control was a wrong turn: it left the camera in the
save room's wall (PR #48; docs/lessons/save-load-placement.md; decision 0017).

## fn_801A3510: memory-card channel service and "is there a save" check

Unit: `src/matching/fn_801A3510.c` (decomp)

Game: tells the title screen whether Continue can be chosen: its menu (fn_801D91F4, and
fn_801D8F18 as it opens) enables the second choice only when this returns 1, that is when a
card is in, mounted, and holds a Skies save.
In: none. Reads and updates the per-channel flag bytes lbl_8034717C[2] (1 checked, 2 has a save,
4 attaching, 8 attached, 0x10 error, 0x20 busy) and the work-area slots lbl_8034718C[2].
Out: 1 when a channel is ready and was found to hold a save (flag 2), otherwise 0.
Side effects: probes each channel (CARDProbeEx fn_80248708, passing NULL for both size
pointers), allocates a 0xA000-byte work area and starts a mount (fn_80248DCC) for a newly
inserted card, and once mounted looks for SA_LEGENDS.000-.006 (fn_801A37D8), then unmounts
(fn_80249008) and frees the work area.
Confirmed: in port runs of the title screen: Continue stayed disabled until fn_801A388C's
"GEAE"/"8P" compare was fixed, then came up preselected (PR #46; docs/lessons-learned.md "A
greyed-out choice that ignores the pad is the game's decision"). The NULL size pointers needed
a CARDProbeEx adapter (src/sdk/card.c, PR #46). Flag meanings read from code.

## fn_801A37D8: does a card hold any Skies save

Unit: `src/matching/fn_801A37D8.c` (decomp)

Game: the "is there a save on this card" test behind the title screen's Continue (via
fn_801A3510) and the save menu's card-full status (fn_801A28F4 picks status 7 over 6).
In: the card channel.
Out: 1 when any of SA_LEGENDS.000 to SA_LEGENDS.006 exists (fn_801A388C returns 0); 0 when none
does or on a card error other than -4.
Side effects: none beyond fn_801A388C's directory reads (lbl_803080F8).
Confirmed: in port runs, through the Continue fix (PR #46; docs/lessons-learned.md "A
greyed-out choice that ignores the pad is the game's decision"); file names read from code.

## fn_801A47D8: load the save menu's resident files

Unit: `src/matching/fn_801A47D8.c` (decomp)

Game: the save/load screen (the card menu, state 1 via fn_801A1834) loads its two resident files
with it, from the DS cache when it holds them.
In: menu (unused); the file names `lbl_802B49A0` and `lbl_802B49B4`.
Out: nothing.
Side effects: fills `lbl_8034716C` and `lbl_80347168` (from the cache, or read into a block
from the current heap with fn_80005B50 and added to the cache); clears the slot words of
`lbl_8034718C` and `lbl_80347184`.
Confirmed: read from code. It busy-waits on the read; it makes progress on the host because the
loader call polls the DVD status, where the platform runs pending callbacks
(docs/milestone-2-plan.md 5.3).

## fn_801A4F30: create a save menu display task

Unit: `src/matching/fn_801A4F30.c` (decomp)

Game: one of the card menu's display tasks (the save/load screen's panels).
In: the owner.
Out: the display task.
Side effects: makes the task with its teardown callback, a 0x58-byte block in slot 0 (retail
+0x24, host +0x28) and the 0x6C-byte panel record in slot 1 (retail +0x28, host +0x30), clears
their modes (the record's +0x54 frame mode among them) and seeds the record's values.
Confirmed: read from code; the slot assignment is the evidence that caught the card menu
overrides reading slot 0 for the panel record (PR #46; docs/lessons/task-slot-offsets.md "Slot 1
taken for slot 0").

## fn_801A51A8: create a save menu display task (sibling)

Unit: `src/matching/fn_801A51A8.c` (decomp)

Game: another of the card menu's display tasks.
In: the owner.
Out: the display task.
Side effects: as fn_801A4F30 with its own teardown callback and constants: a 0x58-byte block in
slot 0 and the 0x6C-byte panel record in slot 1, modes and trailing pointer cleared.
Confirmed: read from code; docs/lessons/task-slot-offsets.md "Slot 1 taken for slot 0" (PR #46).

## fn_801A5BE8: create the save menu display task run by fn_801A5D08

Unit: `src/matching/fn_801A5BE8.c` (decomp+transform: widen)

Game: a card menu display task in one of two variants chosen by a selector.
In: the owner, a 16-bit selector (widened).
Out: the display task.
Side effects: installs fn_801A5D08, a 0x58-byte block in slot 0 and the 0x6C-byte panel record
in slot 1 (marked active, its +0x34 scalar seeded, finalised by fn_801C382C), with the
selector's constants and strings.
Confirmed: read from code; docs/lessons/task-slot-offsets.md "Slot 1 taken for slot 0" (PR #46).

## fn_801A5EB4: create the save menu display task run by fn_801A5FD8

Unit: `src/matching/fn_801A5EB4.c` (decomp+transform: widen)

Game: a card menu display task in one of two variants chosen by a selector.
In: the owner, a 16-bit selector (widened).
Out: the display task.
Side effects: installs fn_801A5FD8, a 0x58-byte block in slot 0 and the 0x6C-byte panel record
in slot 1 (selector at +0x54, +0x34 seeded, finalised by fn_801C382C).
Confirmed: read from code; docs/lessons/task-slot-offsets.md "Slot 1 taken for slot 0" (PR #46).

## fn_801A6244: create the save menu display task run by fn_801A6344

Unit: `src/matching/fn_801A6244.c` (decomp+transform: widen)

Game: a card menu display task (the decomp's note calls it the save/load object); the selector
picks its string, `lbl_803467E8` for 0 or `lbl_803467F0` otherwise.
In: the owner, a 16-bit selector (widened).
Out: the display task.
Side effects: installs fn_801A6344, a 0x58-byte block in slot 0 and the 0x6C-byte panel record
in slot 1 (selector at +0x54).
Confirmed: read from code; docs/lessons/task-slot-offsets.md "Slot 1 taken for slot 0" (PR #46).

## fn_801AC678: discovery list window task

Unit: `src/matching/fn_801AC678.c` (decomp+transform: fp-contract, widen, layout)

Game: inferred the window that shows the discovery list: it draws the frame, the cursor and the
anchor marker (fn_801B5D68), then the page itself (fn_801AC87C). Not confirmed in a run.
In: the window task: mode block (slot 0), window (slot 1), cursor (slot 3), anchor (slot 5),
state byte +0x19; the discovery root lbl_803471B8's slot 2 list (its count decides what is drawn).
Out: nothing.
Side effects: in states 0 and 0xFE draws, bracketed by the retail render-state save and restore;
state 0xFF calls fn_801C3A8C and sets kill flag 0x40.
Confirmed: read from code. Compiled as it stands, the decomp read slot 2 at
host +0x2C where fn_801AC87C's override reads the root's slot 2 at +0x38; the task header views
fixed it (PR #54, docs/lessons/layout-transforms-task-views.md, "No route reaches them yet").

## fn_801B58E0: paged item-list window task

Unit: `src/matching/fn_801B58E0.c` (decomp+transform: widen, layout)

Game: inferred a shop selection panel's list (the task fn_801B5C4C creates): six rows per page of
icon, name and count, with a pulsing cursor. Not confirmed in a run.
In: the task: mode (slot 0, mode byte 1 hides it), window (slot 1), the list (slot 2), cursor (slot
3), anchor (slot 5); the global shutdown flag.
Out: nothing.
Side effects: draws the frame (fn_801C4308), the cursor (fn_801C4228; scale 1 + 0.3 sin, phase
+0x800 a frame), the anchor (fn_801B5D68) and the rows (icon at (16, 12 + 24 * i)); state 0xFF sets
flag 0x40.
Confirmed: read from code. Compiled as it stands, it read slot 2 at host
+0x2C; fixed by the task header views (PR #54, docs/lessons/layout-transforms-task-views.md). The
slot assignment matches fn_801B5C4C's override.

## fn_801B5D68: animate and draw a menu panel's anchor marker

Unit: `src/matching/fn_801B5D68.c` (decomp+transform: layout)

Game: inferred the small animated marker drawn at a menu window's anchor (the 0x18-byte anchor block
the panel creators put in slot 5), in the shop and discovery windows. Not confirmed in a run.
In: the window task: window record (slot 1), anchor record (slot 5; a null anchor returns); the
resource table lbl_802B73A4.
Out: nothing.
Side effects: state 0 clears the anchor's animation record; states 1 and 2 reset the phase, advance
the angle (masked 0x7F00) and draw the table's resource through fn_801C4308.
Confirmed: read from code. Compiled as it stands it read slots 1, 3 and 5
at the wrong host offsets; fixed by the task header views (PR #54,
docs/lessons/layout-transforms-task-views.md).

## fn_801B737C: draw the eight-entry menu column

Unit: `src/matching/fn_801B737C.c` (decomp+transform: layout)

Game: the decomp calls it the pause/status menu column: eight rows whose names appear once each is
unlocked by a story flag, a placeholder otherwise. Not confirmed in a run.
In: menu, a task (position record in slot 1); the flag bitmap lbl_80310B3C; option level
lbl_80310A1C + 0x69; names lbl_802EBF7C[0..7], lbl_802B8F70, placeholder lbl_802B8F94.
Out: nothing.
Side effects: draws the rows 24 pixels apart (locked ones in 0x40201008); sets a newly unlocked row's
seen byte at lbl_80310A1C + 0x64.
Confirmed: read from code. Compiled as it stands it read its task slot at
the wrong host offset; fixed by the task header views (PR #54,
docs/lessons/layout-transforms-task-views.md). fn_801B6E5C's override reads the same table.

## fn_801B94F0: does the shop screen have any items

Unit: `src/matching/fn_801B94F0.c` (decomp+transform: layout)

Game: inferred whether the shop screen's lists have anything to show; fn_801B1EA0 draws the "no
items" message (lbl_802EC04C[7]) when they don't.
In: none (the shop screen lbl_803471B8's slot 3 item lists: the five lists' counts, words 0xF3, 0,
0x51, 0xA2 and 0x144).
Out: 1 when the counts' sum is nonzero, else 0.
Side effects: none.
Confirmed: read from code. Compiled as it stands it read the lists at host
+0x30 where fn_801B914C's override reads them at +0x40; fixed by the task header views (PR #54,
docs/lessons/layout-transforms-task-views.md). Layout of the lists: src/game/include/shop_state.h.

## fn_801B952C: shop item list count by category

Unit: `src/matching/fn_801B952C.c` (decomp+transform: layout)

Game: inferred how many items the shop screen lists in one category (category 0..4 maps to lists 3,
0, 1, 2, 4, as in fn_801B914C and fn_801B1EA0).
In: selector, the category (u16).
Out: the list's count (low 16 bits); 0 for another selector.
Side effects: none.
Confirmed: read from code. Compiled as it stands it read lbl_803471B8's
slot 3 at host +0x30 instead of +0x40; fixed by the task header views (PR #54,
docs/lessons/layout-transforms-task-views.md).

## fn_801BD748: build the sorted discovery list

Unit: `src/matching/fn_801BD748.c` (decomp+transform: widen, layout)

Game: inferred the list behind the discovery page fn_801AC87C draws: the entries of the discovery
table lbl_802ED258 whose flags are set, sorted by their order value. The decomp's note calls them
quest entries; the port's docs call lbl_802ED258 the discovery table (fn_8020DA2C, fn_801AC87C).
In: owner, a task whose slot 2 holds the list; list, an 88-slot scratch list; start, the first slot
to fill; flags 0xB54 + i and 0xC62 + i in lbl_80310B3C; level lbl_803473BE.
Out: start plus the number of entries added.
Side effects: fills the owner's slot 2 buffer from +0x08 with {stage, index, order} items.
Confirmed: read from code. Compiled as it stands it read the owner's slot 2
at host +0x2C instead of +0x38; fixed by the task header views (PR #54,
docs/lessons/layout-transforms-task-views.md).

## fn_801BDAC8: build the sorted discovery list (stage mode)

Unit: `src/matching/fn_801BDAC8.c` (decomp+transform: widen, layout)

Game: inferred the second form of the discovery list (by stage state 0..2 of each of 0x58 entries
of lbl_802ED258), sorted by order and paged six rows at a time. Not confirmed in a run.
In: owner, a task whose slot 2 holds the list buffer; flag 0xC62 + i; level lbl_803473BC.
Out: nothing.
Side effects: allocates and frees a 90-entry scratch list; fills the buffer's items (each through
fn_801BE2F0), a -1 terminator, the count and the row count total / 6 rounded up.
Confirmed: read from code. Compiled as it stands it read slot 2 at host
+0x2C instead of +0x38; fixed by the task header views (PR #54,
docs/lessons/layout-transforms-task-views.md).

## fn_801BEB10: create the shop screen task

Unit: `src/matching/fn_801BEB10.c` (decomp)

Game: opens the shop screen (Buy / Sell / Exit and the gold) when the player chooses to buy
and sell items at a shop keeper, as in Erinn's shop on Pirate Isle.
In: owner task; first, value, third: three settings stored for the screen (third in the state
at +0x128, first in lbl_803473BF, value in lbl_803473BC); their game meaning is not known.
Out: the shop screen task, also kept in lbl_803471B8.
Side effects: sets lbl_803473C0 = 1; creates the task with fn_801BE670 as its per-frame
function; allocates its four blocks: slot 0 the screen state (0x2C0 bytes), slot 1 0x5B8
(the party's stat sheets), slot 2 0x224 (list state), slot 3 the item lists (0x6CC); clears
slot 2's header and the state's 19 words at +0x1F8.
Confirmed: port runs of Erinn's shop compared with Dolphin (PR #88, docs/game/shops.md); the
block sizes and their retail layout are read from code (src/game/include/shop_state.h).

## fn_801C3618: set a panel record's animation state and timer

Unit: `src/matching/fn_801C3618.c` (decomp+transform: widen)

Game: starts a menu panel's open/close animation (about 100 menu callers; e.g. the save menu's
display tasks and the shop's item-detail window, fn_801B5644).
In: record, the 0x6C-byte panel record; state; timer.
Out: nothing.
Side effects: writes the state at +0x46 and the timer at +0x44.
Confirmed: read from code. Contract from docs/lessons/task-slot-offsets.md:
the record lives in task slot 1 (retail +0x28, host +0x30); passing slot 0 (the first card_menu.h
macro) animated the wrong block.

## fn_801C36FC: start a panel transition if its target changed

Unit: `src/matching/fn_801C36FC.c` (decomp+transform: widen)

Game: moves a menu panel toward a new target (the save menu's panels, for one;
docs/lessons/task-slot-offsets.md).
In: interpolator, the 0x6C-byte panel record; duration; target id; target.
Out: 1 when a transition starts, 0 for a null record or an unchanged target.
Side effects: holds Y (target = current, step 0), sets target id +0x48, target X +0x0C, step X
(target - current) / duration +0x14, duration +0x42.
Confirmed: read from code; the record's slot (task slot 1, host +0x30) is
from docs/lessons/task-slot-offsets.md (card menu, decision 0016).

## fn_801C377C: start a panel transition

Unit: `src/matching/fn_801C377C.c` (decomp+transform: widen)

Game: slides a menu panel toward a target (the shop's item-detail window, fn_801B5644; the save
menu's panels).
In: interpolator, the 0x6C-byte panel record; duration; target id; target.
Out: nothing.
Side effects: as fn_801C36FC, unconditionally: holds Y, sets target id, target X, step X and
duration (+0x40..+0x48).
Confirmed: read from code; slot contract from
docs/lessons/task-slot-offsets.md.

## fn_801D91F4: title screen menu input

Unit: `src/matching/fn_801D91F4.c` (decomp)

Game: the title screen's per-frame menu update (three choices). It greys out the second choice, Continue,
(brightness 0.7 instead of 1.0) unless a save is on a card, preselects it when it becomes
available, and moves the cursor with up/down, skipping disabled choices.
In: none. Reads fn_801A3510 (save present), the pad edge bits in lbl_80311A60[0][2] (0x100
confirm, 8 previous, 4 next) and the menu's controls in lbl_8034765C (selector,
enabled[], selector_max).
Out: the chosen entry (0, 1, 2) on confirm; otherwise -1 or -2 (state in controls.state).
Side effects: writes the controls (enabled[1], selector, field_03), the second choice's fade
record and lbl_80311DF0[1]; plays the cursor/confirm sound (fn_80217FF4, handle in
lbl_80347658).
Confirmed: in port runs: DOWN never reached Continue at frames 1360-1460 because it was
disabled, until fn_801A388C was fixed (PR #46; docs/lessons-learned.md "A greyed-out choice
that ignores the pad is the game's decision"). Input bits and brightness read from code.
