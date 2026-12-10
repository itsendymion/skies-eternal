# 0016: Memory card saves in retail's format

Status: accepted (2026-10-07)

The game saves through its own card menu (a task, fn_801A21F8 to save and fn_801A2304
to load, with 33 state handlers in lbl_802EBD30) onto aurora's CARD layer. Before this
the menu crashed as soon as it opened (fn_801A18FC read its payload at the task's retail
+0x24, half of a host pointer), and the title screen never offered Continue.

**Decision:** saves are retail's files, byte for byte. A save the port writes loads in
Dolphin, and the reverse.

## The card

Slot A is aurora's GCI folder, `<user folder>/USA/Card A`. The user folder is the
per-user one SDL gives aurora (`~/Library/Application Support/Skies Eternal` on macOS),
or `--card-dir <dir>` (src/app/main.c, src/sdk/card.c). Aurora names a file
`<maker>-<game>-<name>.gci` (`8P-GEAE-SA_LEGENDS.000.gci`), as Dolphin does, so a
Dolphin `GC/USA/Card A` folder can be copied either way. `--card-dir` is passed to aurora
as its user folder instead of through CARDSetBasePath, which names the region by
`strlen` of aurora's unterminated 4-byte game code (an ASan global-buffer-overflow in
`get_card_region`).

Aurora runs the asynchronous CARD calls at once and calls their callback before
returning; the game polls CARDGetResultCode for every operation, so the order of results
it sees is retail's. CARDGetXferredBytes is a stub (0), so the progress bar does not
move; the menu does not wait on it.

## The menu payload

The menu's 0x270-byte payload (task slot 0) keeps retail layout, as the menu objects of
decision 0012 do, with 32-bit guest addresses in its pointer words: the loaded file
(+0x204), the backdrop task (+0x208), sixteen display tasks (+0x20C), the card scan task
(+0x24C) and the transfer descriptor (+0x258, lbl_803081A4). The decomp's views declared
8-byte pointers there, which moved every later field (the channel results at +0x25C were
read at +0x264, the write phase at +0x26C) and ran past the block. Of the 60 functions
that take the menu task, 39 needed overrides, around `src/game/include/card_menu.h`, and so did
the two that create it (fn_801A21F8, fn_801A2304); layoutcheck's heap check follows the
payload from all 60 (config/layout_checks.json, "card menu"), and reports none now. A display task keeps its panel record in its
slot 1 (retail +0x28, host +0x30), which the decomp's `u8 pad[0x28]; void *value_28`
views read at host +0x28, slot 0.

Four more fixes sit on the path: the directory search fn_801A388C compared the game
code "GEAE" and maker "8P" as a big-endian word and halfword, so no entry ever matched
and the title screen left Continue disabled; the banner and icon TPL files
(fn_801A49E0, TEXGet fn_80252E4C, TEXReleasePalette fn_80252E5C) stored 32-bit offsets
as pointers; the SDK's TEX helpers, which aurora lacks, are compiled from decomp
source (config/platform_symbols.json); and fn_801C5398, which saves the field's view as the
menu opens, gave fn_801CAD3C a 0x24-byte stack record to fill with 0x28 bytes.

## The file

A save is one 0x6000-byte card file `SA_LEGENDS.00n` (n is the slot, 0..6; the comment
and the banner and icon at +0x00..+0x1440), with the game's image at +0x1440: 0x3200 bytes
that fn_801A456C, fn_801A68C4 and fn_801A038C copy from the game's state and fn_801A4354
copies back. On the console the image is the state as it lies in memory, big-endian; on
the host the units store each scalar in host order at its own width. Nothing in the image
is a pointer. The CARD adapters (src/sdk/card.c) convert at the card: CARDWriteAsync
writes from a copy whose image is put in retail order, and CARDRead/CARDReadAsync put a
read image back in host order. src/formats/save_data.c lists every scalar wider than a
byte and the units that give its width:

- the six 0x5C-byte character records of lbl_8030B7F4 (halfwords +0x10..+0x22 and
  +0x3A..+0x42, words +0x24, +0x28 and the six element-experience words +0x44..+0x58),
  the party's counters and gold (+0x342..+0x350), the 0x1FE item and ship-part cells
  ({s16 id, s8 count, u8} from +0x354), +0xC62..+0xC70 and the ship record's +0x157C..
  +0x158E;
- the route (word) and its letter, the field and world-map poses (three floats and three
  words each, from lbl_8030A794);
- the event flags lbl_80310B3C, all words; lbl_80310A1C, all bytes;
- the location and lbl_80310A1C[0x32] (halfwords), the play time in seconds (word), the
  last save's date (lbl_80308198: a halfword year and bytes) and the checksum.

The checksum (+0x31FC) is a XOR of the image's words (fn_801A41EC, fn_801A4684), so it
depends on the order: it is recomputed in the order each side keeps. A read whose
checksum does not hold in retail order is left as read, and the game reports it damaged.

## Evidence

On `tools/routes/opening-antonio.txt` the port saved on the lower balcony (frame 25771)
and Dolphin, from its state at 25839, had the same game state in memory. The port's file
and Dolphin's memory agree on all 4,333 nonzero bytes of lbl_8030B7F4, all of
lbl_80310B3C and lbl_80310A1C, the route and the pose's byte order; 4 bytes differ, three
characters' HP and MP after the random battle, which the two ran differently. The
element-experience words were found this way: before they were listed, 32 bytes of
character records +0x48..+0x58 came out reversed.

Dolphin (GCI folder) loads the port's file and shows it in the list (Lv 2, 0:13); the port
loads a file Dolphin's retail code wrote on the upper balcony (frame 24850). Dolphin
loading the port's save and saving it again gives a file that differs from the port's
re-save only in the play time, the last save's date, the checksum and the GCI directory
entry's time stamp and unused bytes.
