# 0032: Save files, paged in the game's own save list

Status: accepted (2026-11-20)

Endymion's post-parity list asks for "a save screen without memory card slots (save files
only)". Retail's save and Continue screens ask which memory card to use, scan it
("Collecting file information"), then list seven files, SA_LEGENDS.000 to .006 (the scan
caps them at seven, memory_card_scan_slot), three rows on screen at a time. On the port
the card is already a folder of files (decision 0016), so what is left of the card is the
question, its messages and the limit of seven.

**Decision:** `--save-files` keeps the game's own screens and storage and takes the card
out of the way.

1. **Same folder, same files.** Saves stay one retail-format `.gci` each in slot A's GCI
   folder, named as the game names them. Files 1 to 7 are the ones card mode and Dolphin
   list, so a player can switch modes, play.sh's per-save backups and the replay tools
   keep working, and a save still copies to Dolphin and back. A separate folder or a new
   format would have split saves between modes for nothing.
2. **Pages of the retail list.** The list keeps its seven rows; L and R (or left and
   right) turn pages of seven, fourteen pages, SA_LEGENDS.000 to .097. The game's code
   does every read and write: the port only offsets the file number by the page where the
   scan, the save and the load name a file (memory_card_scan_slot, card_menu_confirm_save_or_load,
   memory_card_start_read), and scans the new page at once when it turns
   (card_menu_probe_then_slot_choice). 98 leaves room in the card directory's 127 entries
   (aurora's MaxFiles) for other games' files in a Dolphin folder. A list of any length
   would need new rows and scrolling the retail list has no art for.
3. **The card question answers itself.** card_menu_choose_channel takes slot A as A on its
   button would, and reads the player's B on the list as B on the card screen, which
   closes the menu. A GCI folder can't be missing or unformatted, so the card's messages
   don't come up.
4. **The newest save's page.** Each menu opens on the page holding the newest save by the
   date the game stamps in it, the way retail's load list puts its cursor on the newest
   save (card_menu_file_list_entry); with no save, page 1. The title screen's Continue
   counts a save on any page (memory_card_has_skies_save).
5. **Off on the command line, on in the launcher.** Card mode stays the command line's
   default, so recorded sessions, whose presses walk the card question, and frame-for-frame
   Dolphin comparisons replay unchanged. A recording made with `--save-files` replays with
   it (play.sh records the launcher's flags). The launcher's **Save files** row starts on
   (Endymion, 2026-11-21), the one row that doesn't start the console's way: a player has
   no recordings to keep.
6. **Importing is a copy.** `--import-card <file>` copies the Skies saves on a Dolphin card
   image (.raw, .gcp, read by aurora's raw-card support) or a `.gci` into the lowest free
   numbers as the card starts, renaming each inside its GCI header. It never overwrites a
   file and skips a save the folder already holds, so it is safe to leave set.

7. **The card screen's buttons become the page.** The slot A button keeps its panel but
   names the page ("Page 2/14") where "Slot A" was, so the page sits in the game's own
   frame under the title; slot B's button is not drawn. Rows past the first page show
   their own numbers, #08 to #98, in the game's digits: retail's #01 to #11 are three
   quads each from one digit sheet, and the port draws the quads of any number from them.

**Tested on the Mac (2026-11-20).** The card menu's state table (lbl_802EBD30, 33
handlers, docs/saves.md) confirms the flow the cloud draft assumed: the list is state 9;
B there passes through 0x0C and 0x0D back to the card question (4), whose save-files
answer of B closes the menu (0x1C to 0x20), and after "Saving completed." (0x15) the game
returns to the list, as retail does, until B. Runs from the balcony checkpoint: saves on
pages 1 and 2 (SA_LEGENDS.007, .091), an overwrite, L and R both ways with the wrap, B back
to the field, Continue with only a page-2 save and with saves on two pages (each opened on
the newest save's page and row and loaded it), --import-card from a raw card image and a
.gci (twice: nothing the second time), and card mode against main: opening-antonio-save.txt
writes the same .gci (only the header's write time, +0x28, differs), load-save.txt draws
pixel-identical frames, and the replay suite's shop session compares the same. Under --fast the stamp comes from the virtual clock, so "newest"
there is the later save within its own session.

**Code:** `src/features/saves/save_files.c` (page, numbering, the newest page, the page
buttons, the import) and its calls in `src/game/menus/memory_card.c` and `save_menu.c`,
each marked `skies: --save-files`; docs/saves.md.
