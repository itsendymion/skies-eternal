# Graphics functions

Decomp functions in this area that the port compiles from the decomp (directly or
through build-time transforms), so there is no hand-written copy to carry a doc
comment. Functions with a port copy are documented above their definition instead;
[README.md](README.md) lists both.

## fn_80035518: effect quad builder

Unit: `src/matching/fn_80035518.c` (decomp+transform: widen)

Game: draws the four-corner effect quads of fn_800A2264 (ribbon trail segments, the pod launch's
flak trail), fn_800A2D2C and fn_800A322C.
In: texture resource and index; the input descriptor (four positions, four colours, eight s16
texture coordinates); a mode word; the draw flags.
Out: nothing.
Side effects: copies the corners in the order 0, 3, 1, 2 into 24-byte textured records (uv =
s16 / 255) and submits them through fn_801CE6D0, or 16-byte {x, y, z, colour} points through
fn_801CE1A4 untextured. Each colour is read as one u32 0xAARRGGBB word, so its producers must
store packed words, not bytes in memory order.
Confirmed: the pod launch's flak trail drew yellow until its producers stored packed ARGB words
(the third round of the colour hunt); docs/lessons/argb-colour-producers.md. Mechanics from the
decompiled source (the decompiled source, "fn_80035518 / fn_80035708").

## fn_8009076C: draw fn_8009090C's effect quad

Unit: `src/matching/fn_8009076C.c` (decomp)

Game: draws the textured effect quad that fn_8009090C initialises (callers fn_800D4F00 in mode
0, and fn_8019D598); the world map's moon (fn_8010A834) draws its quad through it too.
In: mode (0 skips the rotation); the quad (host layout, src/game/include/effect_quad.h: texture list,
inline positions, colour words and s16 texture coordinates, translation, rotation, scale).
Out: nothing.
Side effects: binds the texture, places the quad (translate, rotate, scale) and draws its corners
0, 3, 1, 2 through fn_8028A8C0.
Confirmed: read from code; the host layout is effect_quad.h's.
docs/coverage.md records that fn_8010A834 reads the quad at offsets that disagree with this
unit's view, still open.

## fn_80096814: camera state update

Unit: `src/matching/fn_80096814.c` (decomp)

Game: moves a camera towards its target (the decompiled source: an 8-state switch that
builds the basis, moves the camera and turns its angles); which camera is not recorded.
In: camera (the camera record and its target).
Out: nothing.
Side effects: the camera's basis, position and angles.
Confirmed: read from code. The never-run audit found that it passes a 0x28-byte input to
fn_8022DAE8, which copies 0x40 bytes from it; still open (docs/coverage.md;
docs/milestone-3-closeout.md).

## fn_800C6310: the modlight task (map object animated texture)

Unit: `src/matching/fn_800C6310.c` (decomp)

Game: the task registered under the retail resource name `modlight`: a map object whose texture
is animated (fn_800C5EE8 sets it up).
In: object (the task; its slot 0 is the actor, +0x19 the state).
Out: nothing.
Side effects: states 0 and 0xFE set up the animated texture (fn_800C5EE8) and go to 1; state 1
runs fn_800C5D78 when fn_800D2924 reports; any other state releases the object (fn_800C3428).
Confirmed: read from code. Its object held the four `heap` known bugs left after the ladder sweep
(docs/lessons/actor-slot-width.md; docs/milestone-3-plan.md: no route reaches it); they were
fixed in the overrides of fn_800C5EE8 and fn_800C5D78 (PR #85), and `known_bugs` is empty.

## fn_801CAD14: default render-state record (mode 0)

Unit: `src/matching/fn_801CAD14.c` (decomp)

Game: the default render state that callers push before drawing their own layer, for example
fn_801C5398 as the save menu or a shop screen opens over the field.
In: record, a caller-owned 0x28-byte render-state record.
Out: nothing.
Side effects: fills the record through fn_801CAD3C(0, record) (flags 0x32C).
Confirmed: read from code; part of the ASan stack-overflow fix and the caller sweep: a
libclang pass printed the record size at all 121 calls of fn_801CAD14/fn_801CAD3C, and two
more 0x24-byte stack records were found (fn_8012092C, fn_80046DE4) (PR #46, PR #70;
docs/lessons-learned.md "Scan every caller when a record turns out short").

## fn_801CAD3C: fill a render-state record with defaults

Unit: `src/matching/fn_801CAD3C.c` (decomp)

Game: sets up the render state most layers start from (about 120 callers across the field,
menus and battle); a caller then changes fields and pushes it (fn_801CAC7C).
In: mode (0 adds flag 0x4, 1 adds 0x800, others neither); record, the caller's record.
Out: nothing.
Side effects: writes all 0x28 bytes of the record: +0x00 flags 0x328 | mode bit, +0x04 = -1,
+0x08 = 0, +0x0C..+0x18 four floats lbl_8034BCD8, +0x1C = 8, +0x20 = 6, +0x24 = 0. A caller that
declares the record 0x24 bytes overflows its stack by that last word; retail's frame padding
absorbed it.
Confirmed: ASan stack-buffer-overflow at fn_801CAD3C.c:31 when the save menu opened (frame
~25775 on opening-antonio-save.txt), caller fn_801C5398 (PR #46); every caller's record size
checked by a libclang pass, two more fixed (PR #70; docs/lessons-learned.md "A stack record a
callee fills can be larger than the caller's declaration", "Scan every caller when a record
turns out short"). The fields' render meanings are not known.

## fn_801CDC68: line packet submit

Unit: `src/matching/fn_801CDC68.c` (decomp)

Game: submits fn_800A619C's spark trails to the line emitter fn_802AA2F0.
In: a line packet (positions, colours, extra) and its mode bits.
Out: nothing.
Side effects: averages the packet's +0x08 field unless the direct-value flag is set, then draws
through the line emitter under the render state the mode bits pick. The colours pass through
untouched, so they must already be packed 0xAARRGGBB words.
Confirmed: read from code; the colour hunt's fourth round followed the line emitter's callers
through it to fn_800A619C (docs/lessons/argb-colour-producers.md).

## fn_801D0B48: set the render-flag word

Unit: `src/matching/fn_801D0B48.c` (decomp)

Game: switches how the next models draw. On the world map each fldStorm1 storm (fn_800DCB78)
ORs 0x405000 into the word around its draw and restores it after; flag 0x400000 sends its
model through the two-pass translucent draw fn_80230F6C, which is how the cloud walls fade.
In: the new value of lbl_80347220 (read back by fn_801D0B40).
Out: nothing.
Side effects: writes lbl_80347220, read by the render-command dispatcher fn_801D075C.
Confirmed: the cloud walls on the world map, port runs compared with Dolphin (PR #68;
docs/game/world-map.md "How a wall fades"); the flag's routing read from code.

## fn_801D1714: replay the field's recorded display lists

Unit: `src/matching/fn_801D1714.c` (decomp)

Game: the field's post pass, once a frame from fn_801D0F80 when fn_801D184C has recorded
any display lists (lbl_80347274, at most 64, in lbl_80308CF0): sets up the texture objects
over lbl_803476AC (fn_802AC160), makes the frame copy and loads the 2D projection
(fn_802AB608), draws each list (fn_802A8AE4) and clears its slot, then composites with the
route's fog reset (fn_802AC2EC, fn_802AB460), and zeroes the count.
In: none.
Out: nothing.
Side effects: GX state, the frame copy and display lists in the FIFO, clears lbl_80308CF0's
used entries and lbl_80347274.
Confirmed: SKIES_CEL_TRACE_FRAME backtraces of a field frame (Lower City Inn, Nasrad Inn,
2026-11-06): its 2D load is the frame's first (from fn_802AB608), its composite is
fn_802ABB9C's, and the field's effect lists (fn_801D0F80's, e.g. the save crystal) are
drawn in perspective after it returns, then the HUD's 2D (fn_80291428). So a port pass
over "the 3D scene" must wait until lbl_80347274 is back to 0 (docs/bloom.md "When it
runs"; docs/lessons-learned.md).

## fn_801DD9AC: release a texture-scroll slot

Unit: `src/matching/fn_801DD9AC.c` (decomp)

Game: drops one user's reference to a texture-scroll slot (lbl_803474EC for the field,
lbl_803474E4 for portraits) and frees the slot when the last one goes.
In: manager; handle, the public handle (slot + 4).
Out: the remaining count (0 when the slot was freed), or -1 for a handle that is not a live slot.
Side effects: decrements the count; at zero marks the slot free (-1), resets and frees its table
(fn_801E8580) and frees its two buffers, each only when set; decrements the active count.
Confirmed: read from code. Its null checks are what let the fix for the
freed-model teardown work: fn_80109B8C detaches a slot (handle_04 = 0) whose table points into a
file it frees, and this function then skips it (docs/lessons/texture-scroll-slot-after-free.md,
PR #46).

## fn_801DDAB0: acquire a texture-scroll slot

Unit: `src/matching/fn_801DDAB0.c` (decomp+transform: widen)

Game: gives a model a texture-scroll slot, shared with any slot already keyed on it (field manager
lbl_803474EC, 0x80 slots; portrait manager lbl_803474E4, 1 slot).
In: manager; key, the model; resource; other; point, the start position.
Out: the handle (&slot->handle_04), or null when no slot is free.
Side effects: bumps a matching slot's count, or initialises a free one: the coordinate table from
fn_801E84C0 and a sample grid from fn_801DDF48.
Confirmed: read from code; its role in the field teardown is from
docs/lessons/texture-scroll-slot-after-free.md (PR #46).

## fn_801DDCA8: destroy the texture-scroll slot manager

Unit: `src/matching/fn_801DDCA8.c` (decomp)

Game: the field teardown's cleanup of texture scrolling (fn_80101158 calls
fn_801DDCA8(lbl_803474EC)); fn_8000AA08 calls it too.
In: manager.
Out: nothing.
Side effects: for each live slot, resets and frees its table (fn_801E8580) and frees its two
buffers, skipping null ones; frees the slot array and zeroes the manager.
Confirmed: ASan run of opening-pirate-isle.txt: at the teardown after the crystal vision (~30954)
it reset a slot whose table pointed into a028ea07.mld, freed at 30937; retail writes into the freed
file harmlessly. Fixed upstream in fn_80109B8C (PR #46,
docs/lessons/texture-scroll-slot-after-free.md).

## fn_801E39B4: walk a model's node tree

Unit: `src/matching/fn_801E39B4.c` (decomp+transform: layout)

Game: poses and draws a field actor's model, node by node (reached from the actor's +0xE4 model slot
through fn_801E3874).
In: node, the model's root (retail layout: child and next words as guest addresses); descriptor;
value; capture output.
Out: nothing (the transform at traversal index 0x17 in the output).
Side effects: applies each node's transforms, children before siblings.
Confirmed: read from code. Compiled as it stands it read the child and next
links as 8-byte pointers; the guest-address views fixed it (PR #59,
docs/lessons/layout-transforms-guest-addresses.md). lldb counted no hits to frame 34,600 of
opening-pirate-isle.txt at that time.

## fn_801E8580: reset and free a texture coordinate table

Unit: `src/matching/fn_801E8580.c` (decomp)

Game: undoes a model's texture scroll and frees its table, when a texture-scroll slot is destroyed.
In: handle, the table.
Out: nothing.
Side effects: writes the original texture units back (fn_801E85BC(handle, 0, 0)) and frees the
table (fn_801E17E0).
Confirmed: on the ASan stack at the teardown after the crystal vision (fn_801E85BC <- fn_801E8580 <-
fn_801DDCA8 <- fn_80101158), frame ~30954 (docs/lessons/texture-scroll-slot-after-free.md, PR #46).

## fn_80229BEC: the title screen's day, sunset, night and dawn cycle

Unit: `src/game/menus/fn_80229BEC.c`

Game: steps the title screen's sky through day, sunset, night and dawn. It holds each
phase for 780, 240, 780 and 270 frames, then starts the fade to the next and tweens the
scene's light to that phase's preset.
In: the title state (mode, timer, current and next phase, the tween pair); the presets
lbl_802F915C (per phase: an ambient gain, a light colour and a diffuse gain).
Out: nothing.
Side effects: advances the timer and the fade progress; starts a 200-frame tween of the
ambient gain and light colour (fn_801D89D4) and a 260-frame tween of the diffuse gain
(fn_801D8AB4), which fn_802297C4 applies each frame through fn_802A75B0 and fn_802A7598.
Confirmed: read from code; the presets read from the disc's
`main.dol` (2026-11-15: sunset 0.9, 0.5, 0.3; night 0.7, 0.6, 1.0 at 0.57 diffuse and 0.6
ambient; dawn 1.0, 0.8, 0.7 at 0.8). The cycle itself is seen in every title-screen run
(docs/title-logo.md). See docs/design/day-night-cycle.md.

## fn_80230F6C: draw a model twice, back faces then front faces

Unit: `src/matching/fn_80230F6C.c` (decomp)

Game: draws the world map's translucent cloud walls (the fldStorm1 storms) so both sides of a
wall show and blend: the model's hierarchy is drawn once for each face orientation.
In: root, the model's object tree; reached from fn_801D075C when lbl_80347220 has 0x400000 and
the command is 0x10.
Out: nothing.
Side effects: sets up the two lights (fn_8023182C); walks the tree with fn_80230FCC twice, with
lbl_80347884 = 0 and then 1 (it inverts each strip's cull mode in fn_80231360; it stays 1);
resets the shared control words lbl_80347F68..F74 (fn_80296F28).
Confirmed: the cloud-wall fix, port runs compared with Dolphin (PR #68;
docs/game/world-map.md "How a wall fades"). Back faces first is read from the cull-mode choice
(medium confidence in the decomp's note).

## fn_80231688: two-stage TEV setup for a translucent lit model

Unit: `src/matching/fn_80231688.c` (decomp)

Game: sets how a cloud wall's transparency is made: stage 0 multiplies the texture's alpha by
the lit colour channel's alpha, stage 1 multiplies that by the vertex colour's alpha (0xFF in
the middle of a wall, 0 at its edge), giving the soft cloud edge.
In: mode: 1 sets the alpha test to pass alpha > 0 with the depth test after texturing; any other
value passes everything, depth test first.
Out: nothing.
Side effects: GX state only (TEV stages 0 and 1, their orders, inputs and operations, alpha
compare, Z-compare location).
Confirmed: found by forcing the cloud walls' TEV alpha inputs and states one at a time against
Dolphin until only the lit channel's attenuation remained (PR #68; docs/lessons-learned.md "A
host stand-in that reads an SDK object must read the layout of whoever filled it";
docs/game/world-map.md "How a wall fades"). Stage meanings read from the GX arguments.

## fn_8023182C: set up the two lights behind the camera

Unit: `src/matching/fn_8023182C.c` (decomp)

Game: lights the cloud walls' second colour channel with two white point lights just behind
the camera (lights 6 and 7, view-space positions (0, 0, 100) and (0, 0, 110)). Their
distance attenuation is tiny (k0 = 0.0033 and 0.0312), so the channel's alpha saturates except
where a wall turns edge-on to the camera.
In: none. Reads the float table lbl_802F93C8 (100, 15, 0.45, 300 and 110, 110, 0.35, 32).
Out: nothing.
Side effects: fills the light objects at lbl_803168B0 (GXInitLight*: colour, position, spot,
distance attenuation, reads k back with GXGetLightAttnK and divides it by the table's scale)
and loads them as GX lights 0x80 and 0x40.
Confirmed: the world map's cloud walls were missing in the port because the port's
fn_8024F4D0 read k from the SDK's words where aurora's light object keeps the position, so k
became (0, 0, 0.33) and the walls faded to nothing; Dolphin's light objects gave k0 = 0.0033
(PR #68; docs/lessons-learned.md "A host stand-in that reads an SDK object must read the
layout of whoever filled it"; docs/game/world-map.md "How a wall fades").

## fn_80288C68: view-frustum cull test for a model's bounding sphere

Unit: `src/matching/fn_80288C68.c` (decomp)

Game: skips models outside the view. A world-map storm draws with the far plane pulled in to
1,200 units, so this test keeps only the cloud walls within about a cell of the ship.
In: a record with the sphere centre at +0x08 and radius at +0x14 (a Ninja chunk model's);
reads the near/far pair lbl_80345828 or lbl_80345850 (by lbl_80347EA4) and the side planes in
lbl_80345850 [2..5] and lbl_80345878.
Out: 1 when the sphere is wholly outside the near, far or a side plane (culled), else 0.
Side effects: none.
Confirmed: read from code and the cloud-wall investigation (PR #68; docs/game/world-map.md "The
cloud walls are storms on a grid"); callers include fn_80230FCC (radius > 0) and the
model-stream draws.

## fn_8028A8C0: textured coloured triangle strip emitter

Unit: `src/matching/fn_8028A8C0.c` (decomp+transform: wgpipe)

Game: draws textured effect quads (callers include fn_8009076C, fn_800A2830, fn_800B1108,
fn_8014B510 and fn_801CE6D0).
In: count 24-byte vertices (position, colour, s, t); count; the preset's enabled flag.
Out: nothing.
Side effects: selects render preset 0 and writes one GX triangle strip to the FIFO, each colour
read as a 0xAARRGGBB word and rotated to RGBA.
Confirmed: read from code. The colour hunt walked this emitter's callers:
producers that wrote alpha, red, green, blue as bytes put the alpha in blue on the host
(docs/lessons/argb-colour-producers.md).

## fn_80290ED4: depth-mapped coloured triangle strip emitter

Unit: `src/matching/fn_80290ED4.c` (decomp+transform: wgpipe)

Game: draws untextured 2D quads (21 retail callers, among them fn_8010C404 and fn_801B60E8), and
the sprite quads of fn_800A1BA4's fade.
In: count 16-byte vertices (position, colour); count; the preset's enabled flag.
Out: nothing.
Side effects: selects preset 4 and writes one GX triangle strip, z mapped through the current
depth transform, each colour read as a 0xAARRGGBB word.
Confirmed: read from code; its colour producers were fixed in the colour
hunt (docs/lessons/argb-colour-producers.md; fn_800A1BA4, PR #12).

## fn_80291064: depth-mapped textured coloured triangle strip emitter

Unit: `src/matching/fn_80291064.c` (decomp+transform: wgpipe)

Game: draws textured 2D quads (34 retail callers, among them the sprite list fn_801C4074 and the
screen-capture sprites fn_801D4A2C), and fn_800A1BA4's faded sprite quads.
In: count 24-byte vertices (position, colour, s, t); count; the preset's enabled flag.
Out: nothing.
Side effects: selects preset 0 and writes one GX triangle strip, z mapped through the current
depth transform, each colour read as a 0xAARRGGBB word.
Confirmed: read from code; the opening's bars over the text and logo
flash came from a producer that faded this word by byte address (fn_800A1BA4, PR #12;
docs/lessons/argb-colour-producers.md).

## fn_80292000: X-axis rotation helper

Unit: `src/matching/fn_80292000.c` (decomp+transform: retail-literal)

Game: rotates a matrix about X by a Ninja angle (65536 units per turn); with the other Euler helpers,
it poses every character joint.
In: matrix (null selects the global fallback); the angle.
Out: nothing.
Side effects: concatenates the rotation into the matrix (a null matrix sets the fallback marker 5).
Confirmed: the source's 0.017453292f (degrees to radians) is 2π/65536 in retail's .sdata2, read in
Dolphin; with the source value every joint rotated about 180 times too far (characters twisted,
banners torn). The retail-literal transform reads the retail constant (PR #12; decision 0011;
docs/lessons-learned.md).

## fn_80292A60: Euler rotation into the current matrix

Unit: `src/matching/fn_80292A60.c` (decomp+transform: retail-literal)

Game: composes a joint's three rotation angles (Ninja units) into the current matrix; with the other
Euler helpers, it poses every character joint.
In: angles, the x, y, z angles; repeat_z, the order selector (0: Z-Y-X, else Y-X-Z).
Out: nothing.
Side effects: updates the matrix state (lbl_80347EB4, fn_80238B60); sets lbl_80347F70 to 5.
Confirmed: same literal as fn_80292000: 2π/65536 in retail, not the source's degree factor; the
retail-literal transform fixed the twisted characters (PR #12; decision 0011;
docs/lessons-learned.md).

## fn_80292D88: draw a model with a motion (plain sky fish)

Unit: `src/matching/fn_80292C74.c` (decomp; one of the unit's dispatchers)

Game: draws a world-map sky fish without an extra animation (fn_800CA3C0), through the plain tree
walk; such fish never crashed the port, while streamed ones did.
In: arg0, the render object (flags word at +0x00); arg1, the motion; value, the progress. Reads
lbl_80347FD0 and the mode lbl_80346A50.
Out: nothing.
Side effects: sets lbl_80344DE0[0] = 1; may call fn_802AB23C; calls fn_80295E6C with the model
callback fn_802A7680 (flag 0x4000) or fn_802873BC; with flag 0x8000 only in modes 1 and 2.
Confirmed: read from code and the sky fish investigation (PR #88; docs/game/world-map.md "Sky
fish").

## fn_80293544: draw a model with a motion and an input stream (sky fish with an animation)

Unit: `src/matching/fn_80292C74.c` (decomp; one of the unit's dispatchers)

Game: draws a world-map sky fish that has an extra animation: the fish task fn_800CA3C0 calls
it with the fish's render object, model, animation (animation_10) and progress; a fish without
one is drawn by fn_80292D88. Whether a fish has an animation is set by its school (fn_800C926C,
fn_800C9E40).
In: arg0, the render object (flags word at +0x00: 0x4000, 0x8000, 0x10000); arg1, the motion;
arg2, the input record; value, the progress, passed on twice. Reads lbl_80347FD0 and the mode
lbl_80346A50.
Out: nothing.
Side effects: sets lbl_80344DE0[0] = 1; may call fn_802AB23C first; calls fn_8029638C with the
model callback fn_802A7680 (flag 0x4000) or fn_802873BC; with flag 0x8000 only in modes 1 and 2.
Confirmed: the sky fish crash south of Pirate Isle (frame 2,432): every model drawn with an input
stream through this path stepped the stream cursor over the render dispatch's callback; Endymion's
hand-caught fish were the plain kind (inferred from the crash needing the stream) (PR #88;
docs/lessons-learned.md "A curated host layout only takes effect where linkgen gives the object
its own storage"; docs/game/world-map.md "Sky fish").

## fn_80295738: walk and draw a Ninja object tree

Unit: `src/matching/fn_80295738.c` (decomp+transform: layout)

Game: the plain model tree walk: draws each node's model through the render dispatch's callback,
for example a sky fish without an extra animation on the world map.
In: node, the tree (0x38-byte nodes: flags +0x00, model +0x04, child +0x2C, sibling +0x30; guest
addresses in the model file, which the layout transform reads as such).
Out: nothing.
Side effects: per node pushes and pops the matrix (fn_8029295C, fn_80292924), poses it
(fn_802954EC), optionally saves and restores the node around flag processing, and runs the
global node hook and the dispatch's model callback; five levels inline, deeper by recursion.
Confirmed: read from code; the plain draw of docs/game/world-map.md "Sky fish" (PR #88).

## fn_80295E6C: set the render dispatch's callback and walk a model tree

Unit: `src/matching/fn_80295E6C.c` (decomp)

Game: the plain model draw used for a sky fish without an extra animation (from fn_80292D88), and
other plain dispatched draws.
In: arg0, the tree root; arg1, the motion; callback, the model draw callback; value, its scale.
Out: nothing.
Side effects: sets up dispatch record 0 from the motion (fn_802956F0); stores the callback in the
render dispatch lbl_80346A18 (host +0x10: three words then an 8-byte pointer, curated in
config/data_layouts.json); walks the tree (fn_80295738).
Confirmed: read from code; part of the sky fish path (PR #88; docs/game/world-map.md "Sky
fish"; docs/lessons-learned.md "A curated host layout only takes effect where linkgen gives the
object its own storage").

## fn_802AA2F0: line mesh emitter

Unit: `src/matching/fn_802AA2F0.c` (decomp+transform: wgpipe)

Game: draws coloured lines: fn_800A619C's spark trails (through fn_801CDC68), the Draqma hand's
line and two debug shapes (fn_80032FC4), and fn_801EA974's line.
In: a mesh {positions, packed u32 colours, s16 texture coordinates}; count; flags (bit 1 one
line strip, bit 0 a spoke fan with edges, else pairs; 0x80000000 textured; 0x40 the preset's
option).
Out: nothing.
Side effects: sets line width 7 and preset 0 (textured) or 4, and writes the lines to the FIFO,
each colour read as a 0xAARRGGBB word rotated to RGBA.
Confirmed: read from code; the fourth round of the colour hunt fixed its
three producers (docs/lessons/argb-colour-producers.md).

## fn_802AAE5C: alternating strip or closed line loop emitter

Unit: `src/matching/fn_802AAE5C.c` (decomp+transform: wgpipe)

Game: draws effect quads as alternating triangle strips (or closed line loops), among them
fn_800A1EB0's screen-projected quads through fn_801CC6BC.
In: a mesh {positions, packed u32 colours, s16 texture coordinates}; count; flags (bit 31
textured, bit 5 strip rather than loop).
Out: nothing.
Side effects: sets line width 7 and preset 0 or 4, and writes the strip (order 0, n-1, 1, n-2, ..)
or the loop to the FIFO, each colour read as a 0xAARRGGBB word rotated to RGBA.
Confirmed: read from code; its producers drew fading quads yellow until
they stored packed words (docs/lessons/argb-colour-producers.md).

## fn_802AB460: display frame setup

Unit: `src/matching/fn_802AB460.c` (decomp)

Game: part of copying the drawn frame for display at the end of each frame: stores the clear
tint, sets the scissor and copy source from the viewport and the copy, z and blend state.
In: red, green, blue, the clear tint (0..1).
Out: nothing.
Side effects: lbl_80347FDC (tint), GX copy and blend state.
Confirmed: seen in the lldb GX-call trace of the Blackbeard shatter's black frame, where the frame
had been drawn and copied for display (fn_802AB608, fn_802AB460) before fn_80101828's capture
(PR #93; docs/lessons/first-ship-battle.md "A black frame before the shatter").

## fn_802AB608: post-copy display pass

Unit: `src/matching/fn_802AB608.c` (decomp+transform: wgpipe)

Game: the display copy pass after the frame is drawn (called by fn_801D1714): sets the copy
state and, when lbl_80347FE0 is 1, draws a flat-colour quad (lbl_80346A60) over the frame.
In: none.
Out: nothing.
Side effects: GX state, a quad written to the FIFO, the display copy (fn_8024F2F0).
Confirmed: seen in the lldb GX-call trace of the Blackbeard shatter's black frame: it copied the
drawn frame to the XFB address that the shatter's GXCopyDisp later copied the cleared EFB to
(PR #93; docs/lessons/first-ship-battle.md "A black frame before the shatter").
In the field (lbl_80347FE0 == 1) the copy is the scene's red channel (GX_CTF_R8, copy
format 0x28), made before the 2D projection is loaded, and fn_802AB460 composites it back:
a pass that draws over the scene after the copy loses its red (the --cel-shade outlines came
out red until they were drawn before the copy; docs/cel-shading.md, 2026-10-22).
