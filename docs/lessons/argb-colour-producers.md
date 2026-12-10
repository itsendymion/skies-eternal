# Colours built as bytes and read as a word: fix every producer

**Rule:** the vertex emitters read each colour as an 0xAARRGGBB u32. A producer that
writes the bytes alpha, red, green, blue in memory order, or sets the alpha as byte 0
of a word, puts the alpha in blue on the host. Walk every emitter's callers down to the
code that writes the colour, through pass-through helpers, not only the producers in
view.

## Symptom

A fading white effect draws opaque yellow. The clouds that fade in over the opening
text and the cloud bursts after it were yellow; later the pod launch's flak trail drew
yellow, and faded trail segments drew opaque yellow.

The tell: the effect's inputs (nodes, draw state, GX blend and TEV calls, texture
bytes) all match Dolphin's and only the vertex stream differs; a blue-starved colour
where retail shows a faint white one.

## Cause

The quad emitters fn_8028A8C0, fn_80290ED4, fn_80291064 and fn_802AAE5C, and the line
emitter fn_802AA2F0, read each colour as an 0xAARRGGBB u32. Many producers build the
colour byte by byte in retail memory order (alpha, red, green, blue), often through a
union, and hand the u32 on. On a little-endian host that word has the alpha in blue.

## The hunt, in rounds

1. **PR #23** fixed the producers already overridden: fn_800A25E0, fn_800A2830 and
   fn_8014B510 (a new override) take the packed ARGB value of the bytes; fn_800A2D2C
   stores its vertex colours as packed words for fn_80035518; fn_800B1108 packs its
   corner colours before the draw, with retail's `word |= 0xFFFFFF` written as setting
   the red, green and blue bytes.
2. **PR #24** found two more: fn_800B5A04 (trail node push) tested and filled a node
   colour's red, green and blue as retail's `word & 0xffffff`, which on the host
   included the alpha; fn_800D7B28 (the Map / To Bridge / Save option panel) set the
   caption's alpha through bytes[0] of 0xFF100800, which on the host is blue, so the
   caption never faded.
3. **Wrong turn: the plain decomp units.** The fixes stopped at overrides. The plain
   decomp units fn_800A2264, fn_800A1EB0 and fn_800A322C kept the bug, and the pod
   launch's flak trail drew yellow. A caller sweep from every quad emitter found five
   more: fn_8003316C, fn_8003484C, fn_80047A68, fn_800D59CC and fn_8010CB3C. They now
   store packed ARGB words, or build or scale the word by significance.
4. **Wrong turn: the sweep stopped at the quad emitters' callers.** The line emitter
   fn_802AA2F0 had three more: fn_800A619C's spark trails through fn_801CDC68,
   fn_80032FC4 for the Draqma hand's line and two debug shapes, and fn_801EA974. They
   now store packed ARGB words.

Colours built through union bytes or byte pointers outside the emitters' paths are the
same class; the byte-order sweep found two more (the radial ring and fn_8011FC10's
particles): [byte-order-sweep.md](byte-order-sweep.md).

## Fix

Name the channels by significance (`a << 24 | r << 16 | g << 8 | b`), and change every
reader of the same word with its producers.
