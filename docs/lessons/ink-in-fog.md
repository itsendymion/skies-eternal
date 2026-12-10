# Cel outlines in fog: distant islands' lines popping as the ship turns

Found on 2026-11-24 from Endymion's report on the Odin 2 Portal: "heavy flickering on the
world map when turning the ship left and right with cel shading on", then more exactly
"cel-shaded outlines on distant islands near the edge of the fog pop in and out when
turning". His profile: cel shading on, bump maps off, `--fps 120`, Fewer draws off. Fixed in
aurora `caeb871` (merged into skies/toon-lighting as `821152b`) and
`src/features/graphics/cel_shade.cpp`.

## The symptom

Islands far enough out to be nearly the fog's colour kept their outlines at full
strength: near-black lines over a fog-coloured shape, or over nothing visible at all. An
island that far is a few pixels tall, so its silhouette and creases cover a pixel in one
picture and miss it in the next. As the view turns, segments of line appear, break and
vanish. Near islands were fine.

## How it was found

- The Odin's launch line (`skies::launcher` "setting sail with: ...", read from logcat
  without touching the running game) gave the exact profile. A 12-second `screenrecord` only
  caught the ship standing still, so the turn was scripted on the Mac instead
  (`build/macbench/turn.sh`: load a world-map save, turn left and right, capture every
  picture).
- At `--fps 120`, crops of consecutive pictures showed the lines on the far islands
  breaking and coming back. The same at `--fps 30`, 1920x1080: no replayed pictures, no
  governor, so it was not the frame replay, the governor or the day's aurora changes (the
  vertex window and index binding were proven byte-identical, and the draw merge was off).
  It was the cel feature itself, not a regression.
- The ink pass fades its lines from 15% to 50% of the far plane (`m23 / m22` of the
  perspective projection). A temporary trace in aurora's `GXSetFog` showed the world map's
  fog: `GX_FOG_PERSP_EXP2` from view distance 420 to 1280, colour (2b, 39, 46) in the
  storm, with a projection far plane of 60000. So the lines faded from 9000 to 30000, and
  an island at 2000 was almost fully fogged with its lines untouched.
- Endymion's Yafutoma save (file 22, "Yafutoma Airspace", the same card as the Odin's) shows
  it best: islands behind the Yafutoma rock, half lost in the blue haze, drawn in black
  outline.

## Why the fog had to come from aurora

The obvious fix, the fog in force when the ink pass runs, is wrong. The game sets fog per
draw (the trace: about 20 calls a frame on the world map, `GX_FOG_NONE` for the ship and
HUD, the 420 to 1280 fog with far planes of 1200, 25000 or 60000 for the rest), and the
far plane in `GXSetFog` changes the curve: with 1200 against a projection of 60000 the
same 420 to 1280 range never gets past 93%. Only the draw that wrote a pixel knows its fog.
Aurora already writes a normal target for the ink (RGB10A2: normal * 0.5 + 0.5, alpha for
hints), so the fog goes in the normal's length: a draw with fog writes
`normal * (1 - fog)`, and a draw without a normal writes `(1 - fog, 0, 0)` with alpha 0.
The ink normalises the normals it compares for creases and multiplies its strength by the
length at the pixel it inks. Lines fade exactly as the surface they sit on does.

`SKIES_CEL_INK_FOG=0` inks as before, for comparing.

## Before and after

Mac, 1920x1080, `--fps 30`, Yafutoma Airspace, a scripted turn
(`build/flicker/out/yafutoma-before-after.png`, `yafutoma-turn-before-left-after-right.mp4`):
the far islands' lines are gone with the islands into the haze, and the broken segments
over the fog with them; the near islands keep their lines, a little lighter where the
haze starts. The stormy sky save (file 43) shows the same.

The other bench scenes, with cel shading at `--fps 120`, 1920x1080, three pictures each:
the Ixa'taka village and the Dark Rift were byte-identical (no fog in either); Soltis
changed by up to 33 levels in about 1% of pixels, every one lighter (lines fading in the
far part of the shaft, where Soltis fogs).

## The rule

A screen-space pass that draws over the scene (outlines, highlights) must fade with the
fog the way the surface under it does, and the fog must come from the draw that wrote the
pixel: the game changes fog per draw, and the fog state at the time of the pass belongs to
whatever drew last. Edge detection on something a few pixels wide will alias as the view
moves; fading it with the fog hides that where it is worst.
