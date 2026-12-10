# Shops

How a shop works, from Erinn's item shop in Pirate Isle's hideout (2026-10-09, a run of
the port compared with Dolphin) and the decomp.

## Getting there

A shop is a room of its own behind a door: A at the door, and the game walks the player
in (a scene load). The keeper stands behind a counter; A while walking into the counter
starts the talk ("Oh, hello, Vyse! Do come in!"), then a choice: buy and sell items,
talk, or leave.

## The screen

Buy and sell items opens the shop screen, a task the game keeps in `lbl_803471B8`
(created by fn_801BEB10 with four blocks: the screen state, the party's stat sheets, a
third block, and the item lists; `src/game/include/shop_state.h`). It has three choices, Buy,
Sell and Exit, and the gold.

- **Buy** lists the keeper's stock with prices (Erinn: Sacri Crystal 20, Magic Droplet
  40, Curia Crystal 30) and, under it, the item's name, how many the party owns and its
  description. A on an item asks how many (×1), then shows the gold, the cost and the
  total after. The cost line is labelled "Sell" on the Buy screen too, in Dolphin as
  in the port, so that is the game's own text.
- **Sell** lists what the party carries, each with its sell price and count (Sacri
  Crystal 10 × 1). An item sells for half its price.
- For equipment, the page fn_801B28D4 draws compares the item with what each party
  member wears: per-stat differences in red and green, or the next-level values, and
  greys out members who can't use it. Ship parts show the ship's columns instead.

The screen's layouts, cursor lists, stat positions and colours are one block of the
game's read-only data, the menu pool at 0x802B6A18, shared by about two dozen menu
functions; the comparison page reads its stat positions from +0x2434 and its colours
from +0x241C.
