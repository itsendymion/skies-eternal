# Where the player stands after a load is the scene script's choice

**Rule:** after a save is loaded, the scene's script places the player, and a spot is
more than a pose. Moving him means also moving the ground he stands on, and putting
back what the scripts set on the way there: the camera, the scene's colour, its lights
and the ship map. Check in Dolphin where retail puts him first.

## Symptom

A save made anywhere on Alfonso's ship (route 101 'b', the lower balcony, pose (126.9,
-48.0, 97.2)) loads in the ship's red save room at (23.5, 64.0, 146.5).

## Cause

This is retail behaviour. It happens in Dolphin as in the port, and Dolphin's own save
from the upper balcony loads there too. save_restore_game_from_image restores the pose
and sets the script variable 15 to 20000; every scene's start script branches on it. On
10000 (back from a battle) it runs command 0x9C (apply_route_snapshot -> saved_pose_apply),
which puts the player on the saved pose and the ground lbl_803474AC[0]. On 20000 (a load)
it places him itself, with `route_command_kind1(ground, x, y, z, heading)`: me101b's load
branch places him at the save point on ground 5, aims the camera there and turns on the
red alert. Only the world map's load branch runs 0x9C, so the ship comes back where it
was saved.

## Why moving him afterwards failed

Decision 0017's first attempt wrote the saved pose into the player once he had control
(saved_pose_apply's fields): the camera stayed inside the save room's wall and the
room's red light stayed on him for 500 frames. The pose was right; four other things
were the save room's (and on Crescent Isle a fifth was the scene's):

1. **The ground.** The player's ground probe record (0x34 bytes at player +0x1B8) keeps
   the mesh he stands on at +0x2A. light_area_step follows it to pick the light area
   and which objects are drawn. Moving the pose leaves it on the save room's mesh (5;
   the balcony is 7). Retail has a slot for it: the image's halfword +0x1700 is read
   into lbl_803474AC[0], the ground saved_pose_apply uses, but save_build_image_from_game
   never writes it, so it is 0 in every save.
2. **The camera.** Trigger lines run script entries as the player walks: M04104 at the
   door, M06100 on the ladder down to the balcony
   (`camera_effect3_delayed(20.77, 19.95, -91.79, …)`). Where the camera is depends on the
   path, not the spot.
3. **The colour.** The same entries set the fade layer (lbl_80305BA8): the door's
   `fade_mode_on(200, 200, 250, …)` gives the outside a pale blue; the load branch's
   `BBBBBBBBBB` gives `fade_mode_on(250, 10, 10, …)`, the red alert. Dumps of the layer at
   the balcony: colour FAC8C8FF and ranges -200/0/-600/0.1 walking, 0A0AFAFF and
   -1/0.2/-400/0.3 loaded.
4. **The lights and the map.** `BBBBBBBBBB` also starts the alarm's pulsing light tracks
   (`camera_track0/1/2`, which despite their names script the point, ambient and
   directional lights: lbl_8030CEA0 +0xC68, lbl_8030E830), where the door sets them still;
   and the load selects the room's ship map (`select_ship_map(9000)`), the door 9001.
   With the colour put back, the balcony was still magenta from the lights.

5. **The follow camera's angle.** On Crescent Isle (route 17) the camera is a follow
   camera (kind 1), which camera_follow_step turns behind the player as he walks. The
   request that set it up says where it started, so a load with only the request restored
   faced Vyse from the front where the walk had left the camera at his side. Captures of
   the walk (frame 2890) and the load (2790) side by side showed it; the save now records
   the follow camera's rotation and distance limit (lbl_80302F18 +0x70, +0xD0).

Setting the scene's start position (lbl_80347488, fn_80119850) was also tried and was
overridden by the script.

## How it was found

`SKIES_LOAD_TRACE=all` (src/features/saves/load_where_saved.c) logs the ground, light
area, fade layer, light tracks, ship map, pose and camera whenever one changes. A walk to
the balcony (tools/routes/opening-antonio-save.txt, captures at 24000 to 25760) and a load
of the save it makes (tools/routes/load-save.txt, captures from 2150) traced side by side
showed each difference in turn; return addresses of camera_view_request_start, resolved
with `atos`, named the script commands asking for each camera.

## Fix

`--load-where-saved` (decision 0033) lets the load branch run and swaps its placement for
the saved pose and ground, and its camera, colour, lights and ship map for the saved ones,
which the save records in image bytes retail never uses.
