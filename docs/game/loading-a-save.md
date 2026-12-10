# Loading a save: where Vyse stands

What decides where the player stands, and how the scene looks, after a save loads. From
the port's runs of Alfonso's ship (route 101b) and Endymion's saves, the scene scripts
(extracted with `--extract-scripts`, never committed) and the decomp
(save_restore_game_from_image, player_apply_route_command, saved_pose_apply).

## The save remembers the spot; the scene picks it

A save records the player's position and heading (and, separately, the ship's on the
world map). Loading puts them back in memory and sets the script variable 15 to 20000.
Every scene's start script branches on variable 15:

- **10000, back from a battle**: the script runs `apply_route_snapshot`, which puts the
  player on the pose the battle left, on the floor he stood on.
- **20000, a load**: the script places him itself, with
  `route_command_kind1(ground, x, y, z, heading)`, at a spot of its own, most often its
  save point. The world map is the exception: its load branch runs `apply_route_snapshot`,
  so the ship comes back where and how it was saved.

So a field save made away from a save point (with the port's save anywhere) loads at the
scene's save point. On Alfonso's ship that is the red save room, whatever deck the save
was made on, in Dolphin as in the port.

Some scenes place him twice: Crescent Isle's 17i first puts him at a default spot, then
its load branch's. And some load the floor of their spot after placing him: the Lower
City inn basement (5b) places him on a floor the game finds a moment later.

## The floor retail never saved

The pose comes with the floor he stands on: the mesh his ground probe is on, which also
picks the light area, the set of objects drawn and lit. The battle-return path keeps it
(`lbl_803474AC[0]`, the floor saved_pose_apply puts him on), and the save file has a slot
for it: the halfword at image +0x1700 is read back into exactly that variable on a load.
But nothing ever writes it, so it is 0 in every save, from the port or Dolphin. It looks
like a feature that was planned and left out: with the load branch placing the player,
the floor was never needed.

## The look of a spot comes from the way there

On the ship, the camera, the colour and the lights at a spot are not properties of the
spot. Trigger lines along the decks run script entries as Vyse crosses them:

- at the door out of the save room, `M04104` sets a fixed camera, a pale blue fade colour
  (`fade_mode_on(200, 200, 250, …)`), steady lights and the outside deck's map;
- on the ladder down to the balcony, `M06100` swings the camera to look along the hull.

The save room's load branch instead turns on the red alert: a red fade colour, pulsing
point, ambient and directional lights (the script commands named `camera_track0/1/2`
script lights, not the camera), and the room's map. Loaded on the balcony with only the
pose moved, Vyse stands outside lit like the room, with the camera aimed at the room.

The camera can depend on the walk even without trigger lines: on Crescent Isle the follow
camera swings around behind Vyse as he walks, so its angle is the sum of the whole walk.

The port's `--load-where-saved` records these with the save (in image bytes retail never
uses) and puts them back as the scene loads: decision 0033, docs/saves.md.
