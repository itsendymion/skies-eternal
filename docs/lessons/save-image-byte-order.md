# The save image's byte order: check a width map against Dolphin's memory

**Rule:** a host-order block the game writes out whole (the 0x3200-byte save image) has
no swap program to say which scalars are words; derive the widths from the units, then
compare the converted bytes with Dolphin's memory at the same game state. Every nonzero
field the units' accesses missed shows up as reversed bytes.

## Symptom

None in the port: a save written with a wrong width reads back right in the port, since
the conversion is its own inverse, and Dolphin, loading the port's file and saving it
again, writes back the same wrong bytes. Only a retail-written source of the same state
shows the error.

## Cause

The image is copied from .bss blocks (fn_801A456C): lbl_8030B7F4 (0x16A0 bytes, the
party, inventory and progress), lbl_80310B3C (0xD58, event flag words), lbl_80310A1C
(0x120, bytes) and scattered words. The loader lays out no .bss, so nothing in
config/retail_data.json says which bytes are halfwords or words. The units' accesses do,
but not all of them: the six character records' element experience, `s32
element_exp_44[6]` at +0x44..+0x58 (fn_8006F4B0), is indexed by the element inside a
record indexed by the character, which layoutcheck records as an unknown index, so the
first width map had only +0x44.

## How it was found

1. Collected every access to the blocks with layoutcheck's libclang pass
   (`layoutcheck.collect` on build/units-only): direct loads and stores, unknown indexes
   with their stride hint (+0x10 in 0x5C-byte records), and accesses through the
   parameters the blocks are passed to. That gave the character records' halfwords and
   words, the 0x1FE inventory cells ({s16 id, s8 count, u8}, stride 4 from +0x354), the
   flags as words and lbl_80310A1C as bytes.
2. Saved anywhere on Alfonso's ship at port frame 25771 (`opening-antonio-save.txt`), and
   loaded Dolphin's state `s9ck_25839` (same route, 68 frames later), reading
   lbl_8030B7F4, lbl_80310B3C, lbl_80310A1C and lbl_80311AC0 with `read_memory`.
3. Compared byte by byte, tagging a 2- or 4-byte run whose reverse equals Dolphin's.

## Evidence

| Block | Before | After |
| --- | --- | --- |
| lbl_8030B7F4 | 36 bytes differ: 32 in reversed words at records' +0x48..+0x58, 4 values | 4 bytes differ, HP and MP after the random battle |
| lbl_80310B3C | 0 | 0 |
| lbl_80310A1C | 0 | 0 |

Both sides have 4,333 nonzero bytes in lbl_8030B7F4. The route (101, 'b'), the pose's
floats and words, and the play time agree in byte order. A native retail save Dolphin
made on the upper balcony (frame 24850, the same request) differs from the port's lower
balcony save only in the comment's slot number, those HP and MP values, the pose, one
progress flag (the ladder), the play time, the last-save date and the checksum.

## Fix

`src/formats/save_data.c` lists the element-experience words. A field that is zero in
both at the compared point would not show: compare again at a later point of the game
(the world map, Pirate Isle) as routes reach it.
