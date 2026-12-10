# Skies

How the game draws its sky and its clouds, found while prototyping volumetric clouds
(`--real-clouds`, [docs/real-clouds.md](../real-clouds.md)). Every claim here comes from
`SKIES_REAL_CLOUDS_MTX_TRACE` traces of the port (a list of the frame's draws with their
model matrices and callers) on the world map (Endymion's "Mid Ocean" save) and on
Crescent Isle and in the telescope cutscene (the pad29 replay, frames 5900, 13800 and
21950), and from the decomp functions named.

## The sky is a few models round the camera

There is no sky shader and no skybox texture. Each scene's sky is a handful of ordinary
Ninja chunk models, drawn through the plain model path, chunk_cpu_draw_model_plain (the CPU vertex
transform, then the strip walker chunk_cpu_walk_strips_plain). What makes them the sky is where they
sit: each is centred near the camera and is far bigger than anything else, so the camera
is always inside it.

| Scene | Models (view-space position, bounding radius) |
|---|---|
| World map | the sky dome, scaled 6 and centred on the Little Jack (radius about 20,900); then three flat layers that follow the camera, at view heights -291.6, -191.6 and +108.4 (radius about 3,300) |
| Crescent Isle | six layers: a dome (radius 3,700), two cloud skirts scaled 2.9 and 2.7 at height -435 (radius 8,000 and 6,000), and layers at +777, -338 and -210 (radius 3,400) |
| Telescope cutscene | one sky model (radius 8,400) round the camera; the Valuan ship is drawn through the same path but the camera is outside it |

The model's bounding sphere (the 12 bytes at +0x8 of the model header are its centre, the
float at +0x14 its radius; fn_80288C68 culls with it) is how the port tells a sky model
from a ship or a tree: in every scene above, the camera sits well inside each sky model's
sphere (its centre is within 0.03 to 0.27 of the radius), and outside every other model's.
Close up, a tree or a rock on Crescent Isle can hold the camera near the edge of its
sphere (0.75 and 0.94 of the radius), so the test asks for "well inside".

## The painted clouds are part of those models

The clouds you see in the sky are painted on the dome, and the "sea of clouds" below is a
textured layer. On the world map, the two thin layers at -191.6 and +108.4 are drawn late,
after the islands and rocks (the second pass of the field's model list), and they are what
gives distant islands their blue haze. Crescent Isle's dark band of cloud on the horizon
is painted on its skirts.

## A frame starts with a full-screen quad, not a clear

The first draw of a field or world-map frame is a 2D quad over the whole screen
(primitive_coloured_strip_2d, then fn_80290A60, called from the main loop). It writes colour and depth, at
a depth just short of the far plane (the depth buffer reads about 1.2e-5 under the port's
reversed depth, where the far plane is 0). Everything after, the sky models included, is
nearer than it. The copy-clear depth itself is the default 0xFFFFFF (__GXInitGX).

## Most draws are replayed later from sorted display lists

The field records most of its draws into display lists and replays them later, sorted
(deferred_replay_sorted replays the lists that fn_801D184C recorded, through GXCallDisplayList). So
the order in which the game's code issues draws is not the order the GPU sees them, and
any GX state set between two recorded draws lands inside a list. The port's
`--real-clouds` loads the depth range on every draw for this reason
([lessons-learned.md](../lessons-learned.md)).

## The world map's altitudes

The Little Jack flies between -150 and +150 (lbl_80349E04 and lbl_80349E00). The trace
puts the camera at about -142 when level; the world map is Y-up, and wraps x across
±8,400 and z across ±7,200 ([world-map.md](world-map.md)). The lower cloud layer
(view height -291.6) therefore sits a few hundred units under the ship's floor, and
the dome reaches far above the ceiling, so the ship can never reach either.

## The Dark Rift

The Dark Rift (route 122) is Y-up, like the world map, and its light 0 stands straight
overhead (world (0, 1048576, 0)). Its sky is two backdrop models (radius 1,852 and 2,001)
painted with dark, swirling purple cloud; below the ship, the "floor" of cloud is a bank
of translucent sprites (quads from primitive_textured_strip_3d for effect_draw_textured_strip, vertex format 0) and a
few blended field models, all of which write depth over their whole quads. Its frames
start with the 2D quad of primitive_coloured_strip_2d, as other fields' do, but its 3D is replayed after
that and never switches back to 2D, so a pass hung on the switch to 2D runs before the
scene. The first frame after entering loads light 0 under a passing matrix that takes
world -z to view up; every later one takes +y. (Traces of Endymion's "Dark Rift
Entrance" save, frames 2219-2800.)
