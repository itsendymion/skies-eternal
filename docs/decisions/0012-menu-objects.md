# 0012: Menu screens keep their table and node payloads at retail layout

Status: accepted (2026-10-05)

The menu screens (fn_8016E220 .. fn_801C394C) run as tasks on the field scheduler
(decision 0009). Each screen element is a node: a payload-less task from fn_802268E8
whose slot 0 holds a 0xC0-byte payload, and whose address the creators fn_80196B08 ..
fn_801999B4 publish in the screen table lbl_80306F88. An allocation-size survey found
every menu open overflowing its payload on the host, and a survey of the table's users
found them disagreeing about where a node is.

## Node payload: retail layout

The creators allocate the payload at 0xC0 bytes and fill it by retail offset, and so
do the draw-state helpers at +0x74 (fn_8016E818's helpers, fn_8019A15C, fn_80199FFC).
The readers' views declare 8-byte pointers in the draw state and at +0xBC, which put
the kind's record pointer at host +0xC0 .. +0xE0, past the block, and they disagree
with each other. The payload keeps retail layout (`src/game/include/menu_payload.h`):

- +0xBC, the kind's record, and the draw state's layer arrays (+0x94/+0x98,
  +0xA0/+0xA4, +0xAC/+0xB0) are guest addresses (decision 0008);
- a layer's words and the draw state's +0xB8 hold sprite groups, which fn_801D68C4
  returns as host pointers and the decomp stores as `u32`: they hold guest addresses;
- +0x7C and +0x80 are the draw mode and render-state flags passed to fn_801D4F0C and
  fn_801D52A8, 32-bit scalars, though some views declare them `void *`.

Each kind's own record at +0xBC is allocated at its retail size by its creator and
written by retail offset; it keeps retail layout too, its address words being guest
addresses.

## Screen table lbl_80306F88: retail layout

About 200 units read the table, through three views that compile to three host
layouts: raw retail offsets (`*(u8 **)(lbl_80306F88 + 0xD8)`), pointer arrays indexed
by retail word (`lbl_80306F88[0x99]`, 8 host bytes per word) and structs with the
nodes at +0x10 (8 host bytes per node). On the host the three put node 0x95 at +0x264,
+0x4C8 and +0x4B8. No host layout agrees with more than one view, and the state words
at +0x2F4 .. +0x35F, which raw views read in place, overlap where the wider views put
the nodes. A host layout would need every raw view's scalar offsets moved as well as
one of the other views' node offsets, about as many overrides as a retail layout, and
a second, unfamiliar offset rule. So the table keeps retail layout (curated in
`config/data_layouts.json`), like the battle globals and the script runtime state:

- the party descriptor words +0x00/+0x04/+0x08 (fn_80199B60) and the node words
  +0x10 + 4 * id are guest addresses;
- the state words keep their offsets, and units that read only them compile unchanged.

Nodes are tasks, which live in MEM1.

## Task header

Many of these units read a node's or the menu root's (lbl_8034710C) slot 0 at raw
+0x24, which the host header (decision 0009) has at +0x28. The overrides read it
through `SkiesTask`. The root's slot 0 is a holder block of one host pointer, which
fn_80191EC8 allocates at the host pointer's size.

## Addendum (2026-10-05): the shop screen's state

The shop screen task (`lbl_803471B8`) holds its state in slot 0. That state keeps retail
layout too:
- fn_801BEB10 allocates it at the retail 0x2C0 bytes and clears its 19 child-task
  words as `u32` at a 4-byte stride;
- fn_801C3050 and fn_801C2FA0 index them at `0x1F8 + 4 * i`;
- no host layout has a place for the word at +0x1F4.

The words at +0x1F4 and +0x1F8 + 4i hold the guest addresses of tasks, which live in
MEM1. The rest are scalars at their retail offsets. No two of its 20 users' views agreed
on the host, so all 20 read it this way, with the children's visual in task slot 1
(host +0x30).

The shop task's list (slot 2, retail +0x2C, host +0x38) is a 0x128-byte record of
scalars at retail offsets: page count +0x04, item count +0x06 and 48 six-byte entries
from +0x08. fn_801AB580 builds it from the shop table `lbl_802EC0A0`, 43 records of
0x68 retail bytes with a resource pointer at +0x04 and 48 s16 item ids at +0x08. That
table keeps the host layout both its readers' views compile to (pointer at +0x08, items
at +0x10, 0x70-byte records), curated in `config/data_layouts.json` so that every item
is swapped as a halfword.
