# Ladders, ropes, the diving suit and doors

How Vyse climbs, how the diving suit slows him down, and where the time goes at a door
or an exit. Worked out for the quick-move options ([quick-move.md](../quick-move.md))
from the decomp, the disc's `main.dol` and runs of the port (2026-11-20).

## The player's action states

The player actor's action state is the halfword at +0x170 (with a sub-state at +0x172),
and each frame the player task runs the state's handler from a table in the DOL,
`lbl_802E4F50` (26 entries). Read from the disc, the table says which function plays
which part of a climb, which the functions' names (given before the table was read)
do not always say:

| State | Handler | What it is |
| --- | --- | --- |
| 1 to 4 | `player_ground_stand_step`, `field_player_move_tick`, ... | on the ground |
| 5 | `player_ship_dock_at_stop` (0x80113E28) | getting on a ladder: walked to its foot or top by the script mover, then the getting-on motion |
| 6 | `player_ship_take_off` (0x80113630) | getting off a ladder: finishes the rung, then the getting-off motion |
| 7 | `player_ladder_climb` (0x80113934) | climbing, rung after rung |
| 8 | `player_ladder_wait_step` (0x8011356C) | holding still on the ladder |
| 9 | `player_ladder_hold` (0x80113AF0) | on the ladder just after getting on |
| 10 | `player_climb_mount_step` (0x80113084) | getting on a rope |
| 11 to 13 | `player_rope_descend_step`, `player_rope_hold_step`, `player_rope_climb_step` | on a rope |
| 14 | `player_ship_turn_onto_dock` (0x80112498) | getting off a rope |
| 15 to 20 | `player_climb_motion_step`, `player_bars_*`, ... | monkey bars |

`player_action_class` groups them the same way: 5 to 9 a ladder, 10 to 14 a rope, 15 to
20 monkey bars. `player_climb_begin` starts state 5 on a ladder volume (types 0x0E to
0x10) and state 10 on a rope (0x22, 0x23), and only for player variants 0 and 1: in the
diving suit Vyse cannot climb.

## A rung

A ladder is climbed one motion at a time. Each rung's motion carries the body up (or
down) by its own animation: every frame the ladder state samples the motion's offset at
the current motion frame (+0x18C, `follower_sample_offset`) and places Vyse at the
rung's base pose (+0x104) plus that offset. The draw then steps the frame by the rate
(+0x190, 1.0); once the frame passes the motion's last frame it wraps to 0 and sets
+0x198. On that flag the state rebases: the pose it placed from the last sample becomes
the next rung's base. So a rung moves exactly as far as the motion's offset at its last
sampled frame, and a ladder is a whole number of rungs.

Getting off waits for the rung in hand to finish before it plays the getting-off motion
(state 6, sub-state 0), so Vyse always steps off from a rung's end.

## Ropes

A rope has no rungs. Each frame the rope states move Vyse by 0.1 (`lbl_80349DD0`) at a
time, up to 0.4 a frame climbing and 1.1 sliding down, and after each 0.1 test the rope's
end (`collision_list_follow_actor`, which sets state 14 there). The climbing motion
only loops.

## The diving suit

Vyse's look is the player variant, `lbl_80346E88`: 50100 to 50500, index 0 to 4
(`player_variant_index`). In Mt. Kazai's flooded halls the game puts him in the diving
suit, variant 50500 (index 4), and takes it off again on dry floors, with a 29-frame fade
each way (session 36's replay: 22 changes in its first 38,000 frames).

Each variant's 0xA4-byte entry in `lbl_802E54B0` sets the movement globals whenever the
player is set up or changes (`player_change_execute`, `player_route_object_setup`):

| Variant | Speed scale +0x94 | Run from +0x98 | Walk from +0x9C | Motion rate +0xA0 |
| --- | ---: | ---: | ---: | ---: |
| 0, 1 (Vyse) | 1.7 | 1.2 | 0.6 | 1.0 |
| 2, 3 | 1.36 | 0.96 | 0.48 | 0.8 |
| 4 (diving suit) | 0.85 | 0.6 | 0.3 | 0.5 |

The diving suit's row is Vyse's halved: he walks at half speed with his walking motions
at half rate, so his feet keep pace with the floor.

## Doors and exits

A door or an exit is a field script entry the player starts. Pressing A at an object,
walking into an exit volume (`salout_handler_task`, when the player leaves the volume it
touched) or reaching a route marker calls `script_entry_select_number` with the object's
or route's id, which starts the area script's entry of that number, `M%05d`. It starts
nothing while another entry is running, and a scene starts its own entries by name, so a
numbered entry is always the player's doing. In the scripts looked at, objects' entries
are M04xxx and exits' M06xxx (`tools/scripting/fieldscript.py dump`).

An exit's entry walks Vyse on through the doorway (`parse_route_object`, at 0.7 of his
speed), fades to black over 30 frames and asks for the next stage
(`warp_request_stage`). On the Mt. Kazai exit at frame 63391 of session 36 that came to
31 frames of walking, 29 of fade, 61 of loading, 29 of the next area fading in and 23
more before Vyse could move: 173 frames, almost six seconds (the field presents 30 frames
a second, each two fields of the TV), of which the load was the
only part the disc decided. Exits in other places took from 182 to 290 frames.

A door that opens swings by its object's own script command: the entry posts it a type-6
request with tag 0x14 (`post_type6_tag14`), and the object runs
`script_cmd_animate_volumes`, which turns its collision volumes with the model, for 42
frames on the cabin doors of Alfonso's ship (frames 15211 and 15430 of the opening
route). The player has no control from the entry's start until it ends; there is no fade
and nothing loads. A door into another room is a door and an exit at once: the cabin
door's entry swings it, waits, walks Vyse through, fades and warps.
