# Live battle stalls: what the classic game waits for

The light hits' second pass (2026-11-16, [live-battles.md](../live-battles.md)) hung
three times in ways that looked alike from the scheduler: a classic action that never
finished, or never started, with nothing in the air. Each time the classic game was
waiting for an event, or acting on one, that the classic order of play always delivers and live play no
longer did. Each was found by tracing the character's own state, not the scheduler's.

## The deck Burst that never ended

**Symptom.** The deck battle (`SKIES_LIVE=log=2,autoplay=1,round=8`) played its first
Burst, then hung in the second: phase 4, the actor's `battle_action_object_advance` in
its task state 11, waits 0xf, from frame 13163 to the end of the run.

**What misled.** The enemy had gone from its swing (character state 4) into state 11 at
frame 12933 with the swing still in its motion record (record 5), so the state looked
like a "hold after a swing" that the record should release. Four releases were tried:
the ready byte set, the idle state picked (`battle_slot_pick_idle_state`, modes 0 and 2),
a cut to the idle event (which broke the character for good), and a copy of what phase 5
does to every slot after an action (record aimed back at itself, kind and command result
cleared). None changed anything: the record was not what the character read.

**How it was found.** A per-character trace (`log=3`'s "detail" lines: +0xEC, +0xF0,
+0x134, the event handler's step at +0x12, the event's callback at +0xE0) showed the
enemy's event 0x0B handler was `battle_party_character_task` (0x8001A4F0, the hit
reaction for party and enemies alike) sitting in its step 1 and 2, with +0x134 clear.
Its step 2 waits for `battle_input_selected_object_ready`: the character named at the
state's +0x48 (the value `battle_object_switch_to_event` was given, the striker) must
have its +0x134 set, which a character's action sets when it ends. Adding +0x48 to the
trace gave the answer:

```
frame 12931: Vyse    detail: character 11 ... progress 0 step 1 waits for 4
frame 12939: enemy 4 detail: character 11 ... progress 0 step 1 waits for 0
```

Vyse's reaction (the enemy's counter staggered him) waited for the enemy's action to
end; the enemy's reaction (a blow from Vyse's swing) waited for Vyse's. Neither could
end. In the classic game a striker's action always ends before anyone strikes back, so
the wait is always short.

**Fix.** A reaction whose striker is itself waiting in a reaction for it, or is gone, or
has not ended its action in `hold_cap` frames (60), names the character itself at +0x48,
which `battle_input_selected_object_ready` takes as ready at once
(`battle_slot_release_hold`). Never while a classic action runs. Every Burst of the deck
runs then finished (seven in 17,500 frames in the final run, each in about 290).

## The random battle that stopped after a kill

**Symptom.** The s35-sail battle stopped at frame 15515: no swing, no bell, two enemy
spells queued. `idle_frame` returns while `battle_loaders_idle()` is false, and the
scheduler line (`log=2`) said "loaders idle 0".

**Cause.** `battle_loaders_idle` needs `battle_resources_ready`, which is false while
any MLD file is referenced (`battle_resources_pending_total` sums the reference counts
of `lbl_8034739C`'s list, whatever its name says). The loaders trace listed what was
held: `1700000:1 1700001:22 1700002:2 300400:2 300401:2`, all taken at frame 15454.
Logging the return address of `battle_mld_add_reference` and
`battle_mld_file_id_release` (as an offset from the function, since the port stubs
`dladdr`, and resolved with `nm`) showed `battle_attached_effect_model_task` took 300400
and 300401 twice and released them once. That task is an effect Enrique's motion 6
attaches to him. It latches at +0x1BC the moment the character he is aiming at is in a
hit reaction or a dodge (`battle_character_partner_property` mode 0: events 0x0B and
0x20). Without flag 0x8000 it plays until then and fades out; with it, it waits for that
moment to start. Enrique's blow was landed by the mode on its hit frame (motion 6 has no
hit event until 67 frames in) and was quiet (the target was busy), so enemy 5 never
reacted and the effect, with its MLD files, stayed for good.

**What misled.** The same swing's hit event came late (67 frames in) and was
swallowed by returning early from `battle_actor_apply_action_event`. Letting that event
through without landing anything was the first fix tried, and it changed nothing: the
effect waited on the target, not the event (the early return stayed).

**Fix.** When a light swing is over (free, its tail ended, or dropped), the mode ends
its effects still waiting for a reaction (`battle_slot_end_swing_effects`): it latches
+0x1BC as a reaction would, or, for a dropped swing, ends the ones not yet started. The
battle then went on past the kill (the run that found it reached its victory at frame
17901; the final run, with the fixes below, closed at frame 21201).

## The finisher replayed in a scene

**Symptom.** With both fixes above, the s35-sail battle hung again in phase 5 after enemy
5's Call Allies (frame 17231): every ready byte set, resources ready, and `lbl_80347378`
(the third number of the phase trace's "waits") at 64, enemy 6's bit, for good.

**Cause.** `lbl_80347378` is set for a character whose hit reaction ends with the
"will counter" flag (+0xF0 bit 0x04000000, which the hit event sets when the target's
counter roll succeeds), in `battle_party_character_task`'s steps 2 and 8/11; the classic
counter clears it. Live play never runs that counter, so nothing did. The blow came from
Aika: her finisher (motion 6) was free at frame 16899, and on that same frame enemy 6's
blow staggered her. The stagger set her light swing to over (phase 0) on the spot, so the
tail's end, which takes the swing out of the motion record of a character that went into
a reaction, never ran. Her record stayed motion 6, a reaction takes no request, and when
her reaction ended at frame 16968, the first frame of the Call Allies scene, she played
the finisher again; its hit on enemy 6 was a classic hit inside a classic action.

**How it was found.** `log=3`'s per-slot lines: "Aika character 8 -> 11 (record 6 ready
0, swing phase 0)" at frame 16900, then "Aika character 11 -> 8 (record 6 ready 1)" at
16968, and enemy 6 going into states 12 and 32 with F0 bit 0 set at 17226. An earlier
rewrite of the release (`battle_slot_release_hold`, now the reaction's unwait) had
dropped the record reset; putting that back as `battle_slot_cancel_request` was needed
but not enough, because the staggered tail never reached it.

**Fix.** A stagger during a swing's tail only resets the chain; the tail stays the
swing's until the reaction takes the character, and the tail's end then cancels the
request (unless a classic action is the character's own).

## Two smaller ones from the same runs

- **A walk started after a reaction takes no swing.** A hit reaction clears bit 0 of
  +0xEC, which `battle_actor_may_start_action` needs until the motion playing ends; a
  character that walked after its reaction ended never took a swing up again (Enrique
  and Vyse after enemy 6's Magic, "never started playing" every time).
  `battle_slot_enable_actions` now sets it on an idle or walking character before each
  swing is asked for.
- **Phase 5 waited 480 frames after a scene.** An idle character put back to its idle
  state while already idle never sets its ready byte, and phase 5 waits for every
  slot's; the game's own fallback in `battle_slot_readiness_filter` sets it after 240
  frames, one slot at a time (Vyse, then enemy 6, after enemy 5's scene). The mode
  settles such a character after `settle_frames` (12) in phase 5. A hurt enemy idles
  in another event, 7 (the weak stance: slot data flag 0x8000 makes
  `battle_slot_pick_idle_state` pick records 1 and 3); enemy 5 at 30 of 177 HP held
  phase 5 for 640 frames so (frame 18251), until the settle took event 7 too.
