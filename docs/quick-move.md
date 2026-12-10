# Quick moves

Three options that cut the waiting out of getting around, each off by default: with none
of them the game plays exactly as the console does, so recorded sessions replay as they
were played. `src/features/quickmove/quick_move.c` holds them; the game calls them from
the places it would otherwise run at retail speed, each call marked `skies: --quick-...`.

| Flag | What it does |
| --- | --- |
| `--quick-ladders` | Climbs ladders and ropes twice as fast. Every rung ends where the console's does. |
| `--quick-doors` | Fast-forwards a door or an exit the player starts, sound and all, to twice real time. Needs `--fast --pace`. |
| `--quick-diving` | Walks twice as fast in the diving suit (Mt. Kazai's flooded halls). |

How the game climbs, dives and goes through doors is in
[game/moving-around.md](game/moving-around.md).

## --quick-ladders

A ladder is climbed rung by rung: each rung's motion carries Vyse by its own animation,
and when the motion ends the ladder state takes the pose from its last sampled frame as
the next rung's start. Simply playing the motion faster would land that last sample on
another frame, so each rung would travel a little more or less than the console's and
the error would add up over a ladder, leaving Vyse off the rung where he gets off.

So the option never changes the motion's rate. After the draw has stepped the motion's
frame as retail does, `skies_quick_ladder_skip` steps it on by one more of retail's own
steps, unless that would pass the last frame retail samples before the motion ends. Every
frame Vyse is drawn at is one the console draws, and every rung ends on the console's
last frame, so each rung moves exactly retail's distance; only every other frame is
skipped. It applies while getting on (action state 5), climbing (7), the first rung after
getting on (9) and getting off (6, which first finishes the rung in hand), and to the rope
getting-on motion (10).

On a rope there are no rungs: the rope states move Vyse 0.1 at a time and test the rope's
end after each step. The option lets them take twice as many steps a frame (and plays the
climbing loop twice as fast), so he still stops exactly at the end.

## --quick-diving

The diving suit is player variant 50500, whose row in the variant table halves Vyse's
speed, his walk and run thresholds and his walking motions' rate. Once the game has set
the movement globals from that row (`player_change_execute`, `player_route_object_setup`),
`skies_quick_diving_variant` doubles all five together. The result is Vyse's own values
on dry land, so the suit walks as fast as he does anywhere else, his feet keep pace with
the floor, and the collision code sees no speed it does not already handle.

## --quick-doors

Going through a door costs time the player cannot use: Vyse walks in, the screen fades,
the next area loads and fades in, and he walks out (six to ten seconds at an exit), or
a cabin door swings open and he walks through (about a second and a half). Most of
it is the game's own timing, and the load's length comes from the disc's reads
(decision 0015), so none of it is cut. Instead the option plays those frames faster: the
same frames, in the same order, with every tick as the console has it, twice as many to
the second, with the sound sped up and pitched up to match, as an emulator's
fast-forward does. A session recorded with it plays back the same with it off.

It works by the pacing: under `--fast --pace` (play.sh's mode), the virtual clock the
game runs on is held to real time, and for a door `skies_pace_speed` holds it to twice
real time instead. Without `--pace` there is nothing to speed up: plain `--fast` already
runs as fast as the host can, and without `--fast` the game keeps the host's own clock.
The option then does nothing.

What counts as a door is the script's to say. Pressing A at an object, walking into an
exit or reaching a route marker starts one of the area script's numbered entries
(`script_entry_select_number`), and only the player's actions start entries that way: a
scene starts its own by name, and none starts while another is running. When the area's
script is loaded, `skies_script_entry_kind` (src/formats/script_data.c) decodes every
instruction each numbered entry can reach, on every branch, and notes whether it can
swing a door (`post_type6_tag14`, which plays the door object's
`script_cmd_animate_volumes`), change the stage (`warp_request_stage`) or show a message
(`say`, `ask`, `print_text`, the message panels: every instruction that names message
text). An entry that can do neither of the first two is never sped up: a conversation, a
chest, a lever.

- An entry that swings a door or warps and can show **no** message fast-forwards from its
  start, Vyse's walk through the doorway included.
- One that **can** also show a message (a cabin door whose other branch says "Damn… The
  door's locked.", a "What will you do?" before leaving) is armed instead, and
  fast-forwards only from the moment it swings the door, starts a fade or warps (the
  script commands call `skies_quick_door_command`), and only if it has shown no message
  before then. The branch that only says "locked" plays at the console's speed, and so
  does a scene with lines that opens a door, and a choice before leaving.

The fast-forward ends at the first of:

- after a warp, the next area being ready (`field_mode_setup` done, `lbl_803473E8` back
  to 1) with no fade running, or the end of a fade that runs then, so whatever that area
  does once Vyse is there plays at the console's speed;
- with no warp, the door's entry having ended with the player in control again;
- a message showing, or the main mode changing (a battle);
- a door that has not taken the player's control within 30 frames, and 600 frames in all.

A door a cutscene opens is part of the cutscene's script, not an entry the player
started, so it plays at the console's speed.

## What it was tested on (2026-11-20)

Each option was run against the same route with it off, on the Mac, `--fast`:

- **Ladders** (`--trace-action`, the opening route): Alfonso's ship's ladder, from getting
  on (frame 24855) to standing on the deck below, 371 frames off and 217 on; the Little
  Jack's (from 33635, the option from 33400), 261 and 143. Every rung ended at the same
  height (8 units apart, 39.912 down to -48.088 on Alfonso's ship), and Vyse stepped off
  and stood at the same spots ((127.5, -48.088, 113.4) and (130.5, -48, 113.4); on the
  Little Jack (53, 56, 0) and (41, 64, 0)). Ropes were not on either route.
- **Diving** (session 36's pad to frame 8380, then the autopilot across the flooded hall,
  with `SKIES_QUICK_FROM=8300`): 2,514 frames of walking off, 1,289 on, along the same
  path (no point more than 10 units from the other run's), with no waypoint skipped.
- **Doors** (paced, `--pace-from`): on the opening route from 14000 to 26000, five fast-
  forwards (both cabin doors of Alfonso's ship, whose other branch says the door is
  locked, from their swing; a silent door; the door out to the deck; an exit), and on
  session 36 the Mt. Kazai exit at 37670. With the Mac busy with other runs (it ran the
  replay suite's opening at about 60 frames a second unpaced), each played in 52 to 57%
  of the game's time: a cabin door's 23 frames (768 ms) in 369 to 397 ms, the deck door's
  170 (5.7 s) in 2.8 s, the Mt. Kazai exit's 98 (3.3 s) in 1.9 s. The random-number trace
  of every frame and every capture were identical with the option on and off, on both
  routes.
