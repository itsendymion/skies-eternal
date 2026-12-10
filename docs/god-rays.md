# God rays (`--god-rays`)

A prototype: light shafts the console never had, from a low sun behind the clouds. Off by
default; with the flag off the port is unchanged. The code is
[src/features/graphics/god_rays.cpp](../src/features/graphics/god_rays.cpp). Built on
branch `claude/project-thread-kt34sc` (2026-11-05 to 11-06) and brought to main on
2026-11-24, when it also went into the launcher's Prototypes section as **Sun shafts**
(Off, Sunlit, Stormy).

```
build/macos-release/skies-eternal --disc <disc> --god-rays[=sun|storm|light]
```

| Mode | Look |
| --- | --- |
| `sun` (the default) | A sun about 14 degrees up at the scene light's heading, mostly hidden by a cloud layer round it; shafts fan out through the gaps, mostly downward, and fade before the screen's edges. The sky stays blue. |
| `storm` | More cloud, a darker frame away from the sun, harder shafts. |
| `light` | The first prototype: faint shafts from the scene's own light 0, which often stands high and behind the camera. |

## How it works

- **The sun.** The game has no sun object, only light 0 of the scene's light bank.
  `light_bank1_to_view_space` (src/engine/render/light.c) hands light 0's matrix and world
  and view positions to the feature, and the GXLoadLightObjImm adapter matches each load
  of the light to its matrix. The scene's copy is the one loaded under the view's own
  rotation (the matrix stack's base, `matrix_stack_base`), and its matrix is the view's;
  only when no load has it does the most frequent copy stand in. (Counting alone, a model
  drawn under a turned matrix could outnumber the scene: Ixa'taka's islands load the
  light turned 180 degrees, and the sun leapt behind the camera and back.) The sun is a
  fixed direction in the world (its elevation above world up, at the light's heading),
  turned into view space each frame,
  so it turns with the sky as the camera turns and does not move as the ship climbs or
  dives. World up is latched from the view and changes only after 30 level frames agree.
- **The shafts.** A screen-space radial blur: every pixel marches toward the sun's spot
  on screen, summing what the sky lets through (open sky by depth and colour; dark cloud,
  scenery and models block), lit by a glow round the sun. The sum is tone mapped
  (`1 - e^-x`) over the scene.
- **Scenery in the fog** (`fog`, on). Scenery counts as sky by as much as its fog hides
  it, read per pixel from aurora's normal target (its vector's length is 1 - fog), and
  the shafts' share over far scenery (up to 60%, the air in front of it) goes with that
  fog, not with its distance. So an island coming out of the haze blocks the shafts as
  it shows. Before (to 2026-12-07) far scenery past a fixed distance took the shafts
  whatever its fog, and blocked them all at once when it came nearer.
- **Fading.** The strength the shafts are drawn at moves toward the sun's by at most a
  fifteenth a frame (half a second from none to full), so a jump in what it is made from
  (a camera cut, the sun leaving the frame) fades rather than pops; fading out, the shafts
  come from where the sun was last.
- **Where it runs.** At the post pass ([cel-shading.md](cel-shading.md)), after the real
  clouds and the night's stars, before the bloom and the ink. With `--fps` the shafts are
  drawn again in every picture between ticks, over that picture's scene but with the
  tick's sun, so in a fast turn they can trail the sky by up to a tick (33 ms).

## Tuning and debugging

`SKIES_GOD_RAYS="name=value,..."` overrides any tunable (the table in the source:
`exposure`, `decay`, `samples`, `glow`, `core`, `elevation`, `azimuth`, `clouds`,
`cover`, `fade` and the rest). `SKIES_GOD_RAYS_DEBUG=1` to `7` shows the source, the sky
and the sun, the distance, what the sky lets through, the cloud layer, the added light and
the normal frame with a red cross at the sun; `8` shows each pixel's fog (white: hidden). `SKIES_GOD_RAYS_SUN_TRACE=1` logs every
frame's candidates and the sun placed; `SKIES_GOD_RAYS_TRACE=<frame>` logs that frame's
loads of light 0 with their callers.

## Where it stands

- World map: shafts through the cloud layer round a sun that stays put as the camera
  turns (checked by tracking the sky round the sun, not by phase correlation; see
  [lessons/god-rays-and-real-clouds.md](lessons/god-rays-and-real-clouds.md)).
- Fields with open sky (Crescent Isle, the telescope cutscene): the same sun; a canyon or
  a room without sky gets no shafts.
- With `--day-night` the shafts fade with the sun (`skies_day_night_daylight`): none at
  night. By day the sun keeps its fixed height; the clock's sun height and colour are
  step 3 of [day-night-cycle.md](design/day-night-cycle.md#prototype-scope).
- Not yet: the rays breaking through `--real-clouds`' clouds rather than their own cloud
  layer.
