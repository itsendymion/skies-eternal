# The Little Jack missing on the world map: a NaN sway from a mis-laid table

**Rule:** when a model is missing but its scene runs, diff its actor's 0x270 bytes
against Dolphin's before tracing the draw. A NaN in a transform input hides a model
without a crash or a log line.

## Symptom

`tools/routes/opening-pirate-isle.txt`, world map control from port frame ~34520
(Dolphin ~34540): the Little Jack, which sits at the centre of the screen in Dolphin,
is not drawn in the port. Everything else in the frame matched (mean pixel difference
4.4 against Dolphin, every frame from 34520 to 35200).

## How it was found

1. Dumped the player actor (`*lbl_80347450`, 0x270 bytes) in both at the same point:
   Dolphin paused at 35001 (`read_memory`), the port under lldb at 34980 (a breakpoint on
   fn_8023E460 with `breakpoint modify -i 34980` to skip the earlier frames natively,
   then `memory read`).
2. Diffed the words. Guest addresses differ by design (0x918... against 0x80f...), and
   halfword pairs read as words differ only in byte order (+0x174: 0x10000000 against
   0x00001000 is the same two halfwords). The real differences were +0xB8, the sway
   height (port 0xFFFFFFFF, a NaN; Dolphin 0.0147), and +0xC0, its angle.
3. +0xB8 is `factor * sin(angle)` with `factor = (1 - |+0x164| / table->field_08) * k`
   (fn_800D1028, fn_800D1174). `field_08` comes from fn_800D1324:
   `*(float *)(lbl_802E1154 + (mode << 5))`, the first float of ship record `mode` (4).
4. `config/retail_data.json` gave lbl_802E1154 its own host layout from the one
   declaration with a pointer (fn_800CE4B4's `Entry { u8 pad[0x10]; void *value; u8
   tail[0xC]; }`): 40-byte host records, everything but the pointer left as bytes in disc
   order. So the read at the retail stride landed in another record, on big-endian
   bytes, and gave 0; 0/0 made the sway NaN.

## Evidence

Dolphin's records (read at 0x802E1154): 17 of {f32 3.0 or 4.0; u32 flags; s16 sound,
variant (-1/-1 or 5/5, 5/10); s32 id 0x40..0x4B; four retail addresses 0x802B14D8..},
then 24 floats (lbl_802E1374). Readers: fn_800CE4E8, fn_800CF6A8, fn_80114B24,
fn_80115BBC, fn_8011513C, fn_80114950 and fn_800D1324 index at the 0x20 retail stride;
only fn_800CE2B4, fn_800CE4B4, fn_800D0970 and fn_800D1B5C declared host pointers.
After curating the table at retail layout the ship is drawn and sways in step with
Dolphin's, frame for frame (34520..35200).

## Fix

`config/data_layouts.json` curates lbl_802E1154 at retail layout (route names as guest
addresses); fn_800CE2B4 and fn_800CE4B4 are new overrides and fn_800D0970 and
fn_800D1B5C take the retail record, reading the names through `HOST()`. When most
readers of a table use the retail stride, curate it at retail layout and override the
few pointer views, not the other way round.
