# Bump mapping (`--bump-map`)

An option, off by default, that gives the 3D scene's surfaces relief the console never
had. Skies paints its detail into flat textures: the riveted plates, gauges, vents and
grilles of a ship's engine room are one picture on one flat wall, so they look printed
on. With `--bump-map`, what is painted lighter stands out and what is painted darker sinks
in, and each pixel is shaded by how that relief faces a light, so panel edges, rivets and
grooves catch the light and cast a little shade.

| Option | Look |
| --- | --- |
| `--bump-map` | the default relief (depth 5, shade 1.2) |
| `--bump-map=subtle` | shallower relief, a lighter touch (3, 1) |
| `--bump-map=strong` | deeper relief (8, 1.4) |
| `--bump-map=shiny` | adds a highlight where steep relief (rivets, edges, fittings) turns towards the light |

Words combine with commas (`--bump-map=strong,shiny`). For tuning without a rebuild,
`SKIES_BUMP_DEPTH`, `SKIES_BUMP_SHADE` and `SKIES_BUMP_SHINE` override the numbers.

## How it works

The shading is in aurora's shader generator, on the itsendymion/aurora fork (decision
[0019](decisions/0019-aurora-fork.md)); the port turns it on with
`aurora::gfx::set_bump_mapping` before aurora starts (`src/features/graphics/bump_map.cpp`).

No new art is needed: the height comes from the texture the draw already uses.

1. **Which draws.** Opaque, depth-writing draws under a perspective projection, so the
   2D overlay (menus, text, the HUD, which the Ninja library draws with its orthographic
   preset), additive glows and subtractive shadows, and anything that does not write
   depth (skies, decals) are left alone. The height texture is the first TEV stage's that
   samples through a plain texture-coordinate matrix from the model's own coordinates
   (`GX_TG_MTX2x4` from a `TEX` attribute) with no indirect lookup; projected textures
   (shadows, environment maps) never qualify. A draw with no such stage is left alone.
2. **Height and slope.** The height is the texture's luminance. Its slope is taken by
   sampling one texel either side in u and in v (or a pixel's footprint, when the texture
   is minified, so distant surfaces stay calm instead of sparkling). Each of those is two
   bilinear taps half a texel apart across the slope, a slight blur, and a step under 2%
   of full brightness counts as flat: the first run showed the relief turning the
   texture compression's 4x4 blocks into a hammered grain on plain plate and roughening
   low-resolution cut-out edges. A texel is the console texture's, also with a texture
   pack loaded, so a pack's sharper edges give the same depth of relief.
3. **The surface's frame.** No vertex tangents or normals are needed: the face normal
   comes from the screen-space derivatives of the view-space position, and the
   directions in which u and v grow across the surface from those and the texcoord's
   derivatives (the cotangent frame). The relief tilts the normal by `depth x slope`.
4. **Shading.** The game's colour (the TEV result, with its own lighting and painted
   shadows) is multiplied by `1 + shade x (N_bump . L - N_flat . L)`, so a flat area keeps
   its colour exactly and only the relief adds light and shade. `L` is a fixed light at
   the viewer's upper left, in front: it turns with the camera, the way a painter lights
   a relief, so the effect reads the same from every angle. Then fog is applied as before.

Because the relief comes from brightness, it is a guess: dark paint reads as a groove,
light paint as a ridge. That suits machinery, stone, brick, wood and riveted plate well;
a painted dark rivet head reads as a hole, and a face's eyelids get a slight embossed
edge. Characters are not left out: an option to leave them flat (`=scenery`, keyed on
draws without vertex normals) was tried and dropped, because the field's walls carry
normals too and it left out everything; telling models from scenery needs another sign.
A later step could load real normal maps beside a texture pack's images.

With the option off nothing changes: no draw is marked, and the generated shaders are
byte for byte the same as without the code.

## Checks so far

- Shaders: the generator was run outside the game for 18 draw kinds (with and without
  normals, lit and unlit, two stages one of them projected, fog, alpha test, the normal
  target for the outlines, toon lighting, the highlight) and each shader validated with
  naga (2026-11-10).
- In the game (Mac, 2026-11-10, first version with depth 2 and shade 0.9 as the default,
  depth 3.5 and shade 1.1 as `=strong`; `--fast` captures of the same frames with and
  without): Alfonso's Valuan ship's save room, the Little Jack's cabin and hold, the
  Antonio battle and the world map. No shader, pipeline or FATAL errors. The HUD, minimap,
  compass, light cones, sky and battle overlay are untouched; the world-map ship and
  island get relief. That default changed the frame by only 1.3 to 2.3/255 on average,
  visible up close (rivets, crate trim, floorboard grooves); `=strong` read as relief,
  rivets and panel seams catching the light at the upper left. So the defaults were
  raised (now depth 3, shade 1; `=strong` 5 and 1.2) and the blur and the flat threshold
  added. Walking: no sparkle, crawling or seams. Frame time: the field held 30 fps
  exactly with and without, and a 6000-frame `--fast` run took 25.6 s either way.
- Second Mac run (2026-11-10, depth 3 and shade 1 as the default, 5 and 1.2 as `=strong`,
  with the blur and the flat threshold): the hammered grain on plain plate is mostly
  gone, rivets read as rounded heads, and the bed sheet's jagged hem is back to how it
  looks without the option. The default still did not read in a full frame (mean change
  1.8/255), so it moved up to what `=strong` was (5 and 1.2) and `=strong` deeper (8 and
  1.4). `=shiny` glinted like metal on rivet edges, handles, fittings, a belt buckle and a
  lantern, but left pale, chalky smears on wood and plain plate, so the highlight now
  needs steep relief (slope 0.15 to 0.45, smoothed).
- That run first crashed at the first bumped draw on Metal: the height helper had a
  parameter named `bias`, which Metal's shader compiler took for its `bias()` sampling
  option ("called object type 'float' is not a function"). naga accepted the WGSL; only
  the Metal compile caught it. Every name in the generated code now starts with `bump_`.
  The pipeline cache keeps the configs of bumped draws and rebuilds them at the next
  start, with or without the option, so a broken bump shader also broke a later run
  without it until fixed.
- Third Mac run (2026-11-10, the current numbers): Metal compiles the shaders, also in a
  run without the option on a pipeline cache holding bump configs from all three runs.
  The default now reads in a full frame (mean change 3.2/255 in the save room, 2.8 in
  the Little Jack's cabin): rivet rows, crate seams and handles, floor plate seams, a lit
  top edge on the cabin's planks and deeper folds in the sheets. Faces barely change;
  at `=strong` wood grain gets bright streaks and looks brushed. Plain plate shows soft
  swells at the default, as if slightly dented.
- Known: `=shiny`'s haze on plain plate is gone (its brightening there fell from 1.66 to
  0.66/255) and rivets, fittings, plank seams and the lantern frame glint well, but wood
  grain is steep enough at depth 8 to pass the steep-relief gate, so crate faces and
  floor planks still get wavy pale highlights. A mask from the texture itself (colour,
  or a pack's own material map) would be the next step.
