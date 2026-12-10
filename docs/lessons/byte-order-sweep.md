# The byte-order sweep: seven bugs, the triage, and the `endian` check

**Rule:** a value stored at one width and read at a narrower one reads a different part
of the value on the little-endian host. After fn_8002EB4C
([battle-rng-divergence.md](battle-rng-divergence.md)), sweep for the class with
`layoutcheck.py endian`, triage the hits in parallel, and turn the triage's false
positives and misses into rules.

## The class

The GameCube is big-endian; the Mac is little-endian. Most hits of a width check are
fine: a copy through a wider type that is read back at the same byte positions keeps
retail's order. Only a read of a *part* of a value whose bytes were produced at another
width differs.

## The seven bugs

1. **Animated textures never moved.** The command-3 frame tables (fn_800D5584,
   fn_800D57E8) read the mode as the count. A field record's parameter-list payloads
   are in host order by words: `model_data.c` converts command headers as halfwords
   and payload words as words, so a retail halfword of a payload sits at offset ^ 2
   (bytes at ^ 3). fn_800D5584 read the frame table's count from the mode's slot, and
   the length check rejected almost every table.
2. **Keyframe animations stalled.** The command-2 keyframes (fn_801DD8EC, fn_801DD7D8)
   took each keyframe's duration as its value. fn_801DD8EC also stored the step at its
   raw retail +0x12, which on the host is inside the change word, so the step stayed 0.
3. **The radial ring's colours.** fn_800B45D4, its blend fn_800B2EEC and the clock
   colour fn_800B2588 stores built 0xAARRGGBB words from bytes in memory order: red and
   green swapped, the alpha in blue. fn_800B2EEC also read the blend colour as bytes,
   so every reader of the word changed with its producers.
4. **Random particles.** fn_8011FC10 built its colour the same way: it landed in blue,
   and the alpha could be 0, so particles came out bluish and sometimes invisible.
5. **Reversed rows.** 14 selector initialisers (fn_8012813C .. fn_80128E7C) copy 64
   .sdata2 labels (`data:2byte`/`data:4byte`, declared u16/u32) into temporaries and
   store their bytes one at a time. The labels are CodeWarrior's images of local `u8`
   arrays, but were swapped as words,
   so every row kind came out reversed. Curating the labels (sdata2 and rodata) as bytes
   fixed every copier at once.
6. **A sound stream that never played.** The PCM stream path `/SOUND/f7100000s.p04`
   (lbl_802B3E6C, read by fn_80155B78) was swapped as words, so the stream request
   asked for a scrambled file name. Curated as bytes.
7. **Swapped names.** The bucket-4 item records (lbl_802C8774) were swapped as
   halfwords, which pair-swapped their names. Curated as records.

## The triage

1. The first `endian` pass flagged 89 functions.
2. Five triage agents took a group of units each, read-only, and gave a verdict and a
   one-line note per hit. They found the real ones in about ten minutes.
3. Every "real" verdict was then checked by hand. Seven real bugs were left.
4. The notes named the false-positive shapes, which became rules: integer promotion of
   a one-byte union member, accesses through one union member, a label reached through
   `&lbl[i]` (the data half checks it against the swap), an unknown index into .bss.
5. The misses became rules too: a word stored into a local byte buffer whose bytes are
   then indexed (fn_8012813C) is reported now.

## The `endian` check

`tools/port/layoutcheck.py endian` finds narrower or wider views of a scalar through
casts, unions and memcpy. It also checks retail-data loads against the loader's swap,
and heap objects. Reviewed hits are allowlisted in `config/layout_checks.json` with a
one-line reason each: 75 when it landed (PR #42, with 9 new tests), 74 after PR #43,
72 after PR #46.

## Evidence

- An ASan `--fast` run of `opening-antonio.txt` to frame 28400 gave no FATAL and no
  AddressSanitizer report.
- units, datalayout (retail_data.json regenerated from units-only), bridge, prototypes
  and layoutcheck passed: tables 0, views 19 fine, heap 4 known, endian 75 fine and 0
  new; 91 tool tests passed.

## Found on the way, not byte order

Task-slot layout bugs, fixed in PR #43: fn_801AB580, the shop list builder (it walked
the shop table at retail layout and wrote the list into task slot 1 instead of slot 2,
which the shop task reads; only the first item of each record had been byte-swapped
until lbl_802EC0A0 was curated, under decision 0012's shop addendum); fn_801B5644, which
read its window from slot 0 instead of slot 1; fn_801E5F8C, which read actor +0x1B0 as an 8-byte pointer
([actor-slot-width.md](actor-slot-width.md)).
