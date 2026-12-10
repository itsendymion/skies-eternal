# Lighting

How a model in Skies gets its light, and what the port's cel-shading option
([docs/cel-shading.md](../cel-shading.md)) changes about it. So far this is read from the
decomp; nothing here has been measured in a run yet unless it says so.

## The GameCube's model: light per vertex

The GameCube's graphics chip lights in hardware, per vertex. Each draw has up to two
*colour channels* (COLOR0 and COLOR1, each with an alpha twin), and each channel is set
by one call, `GXSetChanCtrl(channel, enable, ambient source, material source, light mask,
diffuse function, attenuation function)` (`fn_8024FAE0` in the decomp). A lit channel
computes, at every vertex,

    colour = material x (ambient + sum over its lights of attenuation x diffuse x light colour)

and the rasteriser blends that across the triangle. The TEV, the chip's programmable
colour combiner, then mixes the channel colour with the textures. Because the light is
only worked out at the corners, a low-polygon model shades softly across each face,
which is a big part of the game's gentle look.

## Skies' presets: the vertex format decides the light

Skies draws its models with Sega's Ninja library, the same engine as the Dreamcast
original, ported to GX. A Ninja model is a stream of *chunks* (`fn_80287F00`,
`fn_80289390`, `fn_802A1374` and `fn_802A6398` are walkers for different model
families), and each vertex chunk names its vertex format. The walkers hand that
format byte to one function, `fn_8029DA24`, which turns it into the channel settings:

| Format byte | Vertices carry (Ninja's chunk types, as Dreamcast modding tools name them) | Light |
| --- | --- | --- |
| `0x29`, `0x2B` | position and normal | COLOR0: diffuse (clamped) from light 0, no attenuation. COLOR1, in mode 1: a specular highlight from light 0 |
| `0x23`, `0x2A` | position and a vertex colour | COLOR0: the vertex colour as material, diffuse from light 0 |
| `0x22`, `0x24` | position only | channels on but with no diffuse function: a flat ambient-plus-light colour, the same over the whole model |

A mode argument picks lit with specular (1), lit without (2) or unlit (0); the walkers
pass `0x29` with mode 0 for some draws. Material and ambient colours come from
registers: `fn_802A7D74` (and `fn_802A88C0` for a second bank) sets them per draw from
a flags word (the material's own colour, white, or the ambient scaled by a global light
tint) and, when the scene's light table changed, re-loads all eight hardware lights
from it (`lbl_80344DE0`, 96-byte records: mask, position, colour, distance and spot
attenuation). Battle effects set their own light pair (`fn_802A1B54`): a tinted main
light and a second one that can tint, repeat or black out the first.

So, read from the code: most of the game's models are lit by a single directional light,
diffuse plus an optional specular, over an ambient colour, and everything else (sky,
effects, pre-lit scenery, 2D) is unlit or vertex-coloured.

## What cel shading changes

The option leaves every preset alone and changes what a lit channel does with its
lights (aurora, decision [0019](../decisions/0019-aurora-fork.md)): it lights per pixel,
puts each light's diffuse term in three flat bands, and gives the specular highlight a
hard edge. That covers the `0x29`/`0x2B` and `0x23`/`0x2A` models above. The flat
`0x22`/`0x24` presets, unlit draws and the ambient term are untouched, so pre-lit scenery
keeps its painted light and only the models the game actually lights get bands. The ink
outlines come from the depth and normal buffers and are drawn over the 3D scene before
the 2D overlay (the switch is the Ninja library's projection presets: `fn_8029CB74`
loads the 2D projection, `fn_8029C8A0` and its siblings the 3D one).

## How the game makes things glow

There is no bloom or blur pass on the console: glows are painted on. Spells, save
crystals and the sun are sprites and meshes drawn with an additive blend (`GXSetBlendMode`
with destination factor `GX_BL_ONE`), which brightens whatever is behind them. Counted in
port runs (`SKIES_BLOOM_SURVEY=1`, 2026-11-06), a spell in battle switches to an additive
blend about 60 times a frame (Pyri, Wevli), the Nasrad Inn's save crystal 36 to 48 times,
and the world map once or twice. In the field these effects are drawn in perspective
after the display-list pass `fn_801D1714`, and the HUD after them. The port's `--bloom`
option adds a real glow on top of these sprites ([bloom.md](../bloom.md)).
