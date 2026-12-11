# Lessons learned

Things the port taught the hard way. Each item is something that cost a run or a
wrong turn. Add one when that happens again. Lead with the rule in bold, then tell the
case, so the next reader can recognise it:

- **the symptom** as it showed: the frame, the scene, what was on screen or in the log;
- **the cause**, down to the function, field, offset or value (`fn_8002EB4C` read the
  halfwords 0x0D, 0x0C of a copied word in host order, so 0x0C came first);
- **how it was found**: the method or tool, and what misled on the way;
- **the evidence** that settled it: counts, frame numbers, addresses, before/after
  numbers (all 1,138 RNG calls matched Dolphin after the fix; mean pixel difference
  21-26 before, 2-3 after);
- **the fix or the rule** to apply next time.

Keep the specifics: they are what make an item useful, and what the owner reads. When a
case needs more than a short paragraph (a hunt with several steps, tables, traces), write
it up in its own file, `docs/lessons/<topic>.md`, and keep the item here to the rule, a
one-line case and a link to it. This file stays an index someone can read through.
[docs/lessons/README.md](lessons/README.md) lists the case files.

[porting-playbook.md](porting-playbook.md) distils this file into what to set up and
sweep for when starting another port.

What we learn about how the game itself works goes in [docs/game/](game/README.md),
one file per topic.
What a fix teaches about a single function goes on that function: a doc comment on the
port's copy, or an entry in [docs/functions/](functions/README.md).

## Running and verifying

- **Put captured pictures on the audio dump's timeline, never at a fixed rate: under
  `--fast` a tick lasts as many fields as the game waited, and the dump runs through every
  one of them.** Endymion heard the landing page's title clip (2026-12-07, made from
  a6594d74) with its menu sounds well after the presses. Measured in the clip, every page
  turn's sound came 2.52 s after the page turned (four turns, pictures at 35.53 to 42.53 s) and each
  cursor blip 2.55 s after the cursor moved; in the run's own dump the sounds start 12 ms
  into the tick after the press, as they should. Cause, two halves: the encoder showed two
  pictures a tick at 60 a second (30 ticks a second) and played the dump straight on from
  the first tick's sample; but the run had no `--retail-disc-polls`, so each refill of the
  title's streamed song stretched a tick to 6 to 9 fields (one tick in 27; decision 0031,
  [lessons/stream-refill-judder.md](lessons/stream-refill-judder.md)), and the card's file
  scan (ticks 4817 and 4820, 18 fields each) and loads (16 to 34) hold a tick too. The
  dump, on the virtual clock, took 1,148 to 1,275 samples a tick where 30 a second gives
  1,067 (the log's "the dump is at sample" lines: 4,928,000 at 4100, 5,051,360 at 4200),
  so the sound fell 0 to 1.2 s behind over the intro segment (ticks 960 to 1330) and 2.5 s
  behind by the save list. Even at two fields a tick, 60 pictures a second runs 0.1% fast
  of the console's 59.94 fields (60 ms a minute). Found by reading the dump lines per 100
  ticks, `--trace-frame-time` (ticks of 100 to 157 ms every 27 ticks, and 484 ms at the
  title's load) and onsets in the dump (1 ms RMS) against the clip's picture changes.
  It is general: the live-battle clip (session 35 replayed, ticks 12300 to 13199) held
  2 fields a tick to 12695 and then lost 4 to 12 fields at a time (loads, and a stream's
  refills every 28 ticks from 13063), so its sound runs from 0 to 680 ms late by the
  end; the field-walk clip loses about 0.37 s near tick 5000.
  Fix: `--dump-audio` writes `<file>.ticks.txt`, the dump's sample at the retrace that
  shows each tick (`skies_audio_dump_tick`), and the landing encoder
  (build/landing/work/encode.py) puts tick T's last picture at that sample and the
  in-between one a field before, at 59.94 pictures a second, holding a picture through a
  long tick as the console does. Clips that replay no old recording also take
  `--retail-disc-polls`, so the song's refills don't hold pictures at all. The new title
  take (that flag, the same presses, ticks 960 to 1330 and 4201 to 5625) holds pictures
  only at the card scan (17 frames twice) and the save's load (15, 5 and 33); every press's sound now starts 3 to 8 ms before the first picture showing it,
  and the joined 59.94 fps clip within one frame (17 ms).

- **A tool that reads the game's state at the frame boundary must check that what it reads
  is still set there: some game pointers live only between a task's step and its draw.**
  The waypoint pilot (docs/routes.md) never confirmed a dialog page or answered a choice:
  on session 35's route it landed at the Dark Rift (frame 1633), Vyse's first page waited
  for A, and the run failed 12,000 frames later ("the map never came"); the replay's
  `--trace-events` file had no `message page` or `message choice` line at all. Both read
  the window's state block through `lbl_80346E60`, which `message_window_task_step` sets
  and `message_window_draw` clears every frame, so at the boundary it is always NULL
  (a `SKIES_EVENTS_WINDOW` trace printed state 4, flags 0, pointer 0x0 for each frame of
  the page). The same run showed two more of the kind: the Dark Rift (route 122) is flown
  in the Delphinus though it is not the world map (the route word 0x63 the tools took for
  "the sky"), and the discovery card waits for A outside the dialog window. Rule: when a
  sensor reads a game pointer or a mode word, check it on a replay against what is on
  screen before building on it; where the game clears it within the frame, keep a copy
  where it is set (a `skies: --trace-events` hook), as `skies_events_window_block` and
  `skies_events_ship` do. The run's failures and fixes, in order:
  [lessons/waypoint-pilot-s35.md](lessons/waypoint-pilot-s35.md) (2026-12-07).

- **Check the frame size a `--window-size` run got before trusting its aspect: macOS
  shrinks a window wider than the display to fit it.** A 32:9 check of the widescreen
  menu pins (2026-11-24) asked for `--window-size 2560x720`; on Endymion's Mac (a display
  1728 points wide) the window opened at 1728x720, a 2.4:1 frame, and the log said
  `frame 3456x1440: width factor 1.800` where 32:9 gives 2.667. The captures looked
  plausible (the panels at 21:9's edges, give or take), so only the sheet's tile widths
  gave it away. Rule: read the widescreen log's `frame WxH: width factor` line (or the
  capture's size) for each aspect; ask for a window that fits, keeping the shape
  (`--window-size 1706x480` for 32:9).

- **A battle compared with Dolphin is checked for the moves the enemy chooses, over a
  fight long enough to use its whole moveset, not only for how the effects draw; and a
  move-choice difference is a bug until the RNG says otherwise.** The ship-battle AI rules
  (`/field/rNNNa.tec`) were read byte-swapped from the first ship battle until e30bf5dd
  (2026-11-17), so 62 of 63 enemies only ever played rules of kind -1 or 0 with weapon
  unit 0: no magic, focus, guard, or second cannon (see "Disc data" below). It hid through
  every soak and ship-battle Dolphin check since Recumen (session 20) because: (1) soaks ran ship
  battles under `--easy-battles`, which holds the enemy at 1 HP, so it sank on the first
  volley and rarely got a turn of its own; (2) the turns it did get looked normal, a
  cannon shot with its banner and damage; (3) nothing crashed or drew wrong, and the
  Dolphin checks looked at how frames drew, not at the move each side picked each
  round. Only Draco (route 530) broke visibly, because its first rule
  names weapon unit 3. Rule for every battle comparison: run it with the party held and
  the enemy at full HP (`soak.py run --guard`, `--invincible`, and
  `oracle.py replay --invincible-from` for Dolphin), list the enemy's move per round in
  both (the banner names it), and compare the sets of moves as well as the order. Battle
  RNG is seeded from `OSGetTick`, so the order can differ legitimately between runs; an
  enemy that repeats one move where Dolphin's uses several, or a move Dolphin never
  shows, is not RNG. Before calling an order difference RNG, match the seeds and diff the
  RNG streams (items below).
- **A cheat that holds a value each frame can't stop what happens inside one frame.**
  `--easy-battles` refilled the party's HP once a frame, yet Fina was knocked out by one
  hit in Endymion's session 36 (2026-11-17, first battle, frame 29184): an enemy's Burst
  did 1854 to her 1657 maximum. The game rolls the knock-out when it resolves the hit
  (`battle_action_damage`: state 5 when the damage is at least the HP at that moment)
  and applies it when the hit lands (`battle_member_retire_defeated`), both before the
  next refill, so any hit bigger than a whole HP bar gets through; the shortest bar
  (Fina's) shows it first. Endymion guessed the cheat skipped a party slot; it covered all
  four. Found by reading where HP drops, then confirmed by replaying pad36 on main (her
  HP 0 from frame 29184, down until the battle ended) and on the fix (one "kept party
  slot 2 up" line, she is thrown back and gets up with a full bar, the battle ends
  normally). The fix hooks the knock-out itself (`skies_easy_battles_holds`,
  `skies_easy_battles_spare`; docs/cheats.md). A cheat that must hold a rule, not a
  value, belongs at the point the game decides it.

- **To check a soak's battle in Dolphin, request its formation; don't follow the roam.**
  A Damyun spell in session 36's zone-4 soak (2026-11-17) filled the screen with flat
  magenta, (150, 0, 150). Replaying the soak's own recording in Dolphin from a checkpoint
  at the soak's start (`--follow --sync --seeds --encounters-from`) met a different
  battle 450 frames early (snakes, no urchin); after it the sync waited 6,000 frames for
  the port's battle to end while Dolphin's Vyse stood still, twice, and no battle of
  Dolphin's matched the port's. What worked: watch `lbl_803097F0` in the port to get the
  battle's formation (23) and stage (39), then post the request's five words
  (`fn_800C1A34`, the 2026-11-15 item below) at the same port frame in both, with
  `--invincible-from` and a guard-only `cast`. Both started the battle on the same port
  frame, the urchin cast Damyun at the same frame, and Dolphin's frames had the same
  magenta: the effect's own fill, not a missing texture.

- **A soak's battle that "never ends" may be the autopilot waiting, not the game.**
  Session 36's Mt. Kazai boss (2026-11-17), fought with `--invincible-from` and a
  guard-only `cast`, sat on Vyse's command ring from frame 52,949 to the end of the run,
  10,000 frames. The game was fine, waiting for input: `cast` pressed LEFT and A at
  fixed frames as the ring opened, while it was still swinging in (the camera mid-move
  in the capture), so both were dropped; the ring never left its input state (task
  `lbl_80347318` +0x19 = 3), so `ring_reset` never re-armed and `cast` waited for a turn
  end that could not come. Earlier rounds had guarded in 27 frames each. The Dolphin
  caster had met the same thing on 2026-11-16 and pressed by the ring's cursor (the menu
  record's `selected`, -1 while it turns); the port's `cast` now does too, and the rerun
  guarded 88 turns over 9,000 frames. Before reporting a stuck battle, read the
  autopilot's last `cast:` line and look at a capture: an open ring with no "turn ended"
  after it is the driver.

- **Post a requested battle during free walking, never near a scripted one.** To fight
  session 37's Muraji (event `0x17`, stage 69) and Red Guards (`0x41`, stage 68) on their
  own, guard-only (2026-11-17), the first try wrote the request's five words
  (`fn_800C1A34`, docs/game/random-encounters.md) at frame 1,390, on the bridge where
  the first Tenkou fight begins. The Tenkou fight started at 1,434 as usual and ours
  never did. The watches showed why: the script had posted its own request at 1,387
  (`lbl_803097F0` = `0x00380038` from that frame), so the pending flag was already set;
  ours overwrote the words of a request the scheduler had already taken, and the
  guard-only Tenkou fight never ends, so nothing ever came back to ours. Posted at frame
  3,500, during free walking between the first two fights, both requests started their
  battle at 3,549, in the port and in Dolphin. A script posts its request about 47
  frames before the battle; read the watches for the window and stay out of it.
- **`roam guard` stalls a ship battle; drive one with the ring held on Attack.** Both
  session 37 ship battles (the Draco and Bluheim, 2026-11-17), run with
  `--invincible-from` and `roam N guard`, sat on the first turn that offered the Yamato
  Spirit: `roam` presses A on the cannon list, and A on a greyed-out cannon does nothing
  (the menu's own choice, as on the title screen's Continue below). With the ring held on
  Attack (cheat `8 0x8030673B 0x03`, docs/ship-battle-driving.md) and an autopilot that
  repeats A, Down × (k mod 4), A, each crew member landed on a different cannon each
  round: the Draco ran 11,500 frames to its sinking and the results screen, and Bluheim
  12,000 frames with its Blue Winds special. The pattern was already in
  docs/ship-battle-driving.md; the soak skill now points ship battles there.
- **A soak that starts in a stretch of scenes plays the story forward.** Session 37's
  world-map soak started at frame 21,200 (route `0x63`, zone 6) because the zone list
  showed the world map there; the session soon sails into Yafutoma, and `roam` presses A
  when it has no control, which turned every page of the scenes. The soak ended on the
  Valuan ship's deck, with its 6 battles fought on the deck and the world map. Useful,
  but not the stretch it was meant to soak; the real world-map soak started at 69,200,
  after the last scene, and met 7 battles. Pick a soak's start where the route stays the
  same for the soak's whole length (`soak.py zones`), not where it first appears.
- **Count port runs with `pgrep -x skies-eternal`, never `pgrep -f` on its arguments.**
  Launchers waiting for a free slot (at most three port runs across all sessions) counted
  `pgrep -f "skies-eternal --disc"`, which also matched their own shells and monitors
  with that text in their command line, so they saw three runs when there was one and
  waited forever. `-x` matches the process name only.
  The same trap caught a queue of Dolphin runs (2026-11-17, `build/shipsweep/lanes.sh`):
  each lane waited with `pgrep -f "dolbattle.sh b530 "`, and two of my own monitor shells
  had that text in their command lines, so the lane never started. Match a pattern that
  cannot match itself (`dolbattle[.]sh`), and stop stale monitors.

- **A replay that follows the port's path must let the player walk while sync holds.**
  Dolphin's runs of sessions 23, 24 and 35 (2026-11-17) each left the port's path at
  their first room exit (port frames 5,527, 1,737 and 1,688): the port's room change came
  and Dolphin's never did, though Dolphin's player stood 0.0 units from the port's. When
  a sync change is late, `oracle.py replay --sync` holds the port frame (the shift grows
  a frame at a time), and `--follow` then put the player back each frame where the port's
  stood the frame before the change: he took one step with the held stick and was put
  back, one step short of the exit trigger, until the hold gave up after 240 frames.
  Session 23's run then walked into a villager's conversation and never reached route
  509. The tell is a `no <word> = <value> (port frame N) after 240 frames; skipped` for
  `80311AC4` (the route) right after a line saying the player was 0.0 units off. `--follow`
  now places no one while the port frame is held.

- **A follow can't keep the random chain in step, so write it: `--follow-rng`.** Every
  Dolphin follow of session 41 (2026-11-19) lost Endymion's path, and the first two seemed
  to lose it at his save (25,450): Dolphin never set the card-work flag there, and never
  left Crescent Isle. Its state at port frame 25,300 showed why. It was outdoors at the
  lookout tree with "The Moonfish was caught." on screen, while the port's Vyse was in
  the Delphinus's save room. Dolphin had been stuck at the lookout since about frame
  2,550, and the follow had kept writing the port's coordinates into the wrong room
  (gap 0.0 units the whole way). The tell was sync lines that were skipped for the fog
  words (`80305be8`/`80305bf8`) at 2,551, 2,979 and 5,496: room changes that Dolphin never
  made. Captures every 10 frames showed the port catching the Moonfish on Endymion's A at
  about 2,330. Dolphin still had the targeting reticle up at 2,300; its fish was caught
  45 frames later, and a second one after it. That second fish's message ate the presses
  that should have walked him away. The chain (`lbl_803469A8`) is drawn 30 to 70 times a
  frame in the field, and the replay's frame alignment wobbles by a frame (shift +16 at
  the load, +14 after), so the two chains were a few draws apart all the time. Dolphin
  sat at the port's state of 2,227 at 2,242, but differed at the frame Endymion pressed A.
  `replay --follow-rng <the port's --trace-rng file>` writes the port's state before each
  port frame. With it, Dolphin's reticle, fish and catch matched the port's frame for
  frame (mean pixel difference 16 to 21, against 40 and a different screen). So the
  Moonfish code agrees, and the follow keeps the path. Leave it off, or stop it with
  `--follow-rng-until`, where random outcomes are what's compared (an enemy's moves
  from a battle's state). Two more things this run taught:
  - Endymion's save can't be dropped from a pad by zeroing its presses alone. The sticks
    held while the menu was open then walk Vyse in the field: 13 units off by 25,650,
    short of the stairs where "Return to your ship" opens. Writing his recorded position
    (`--trace-pos`, heading the s32 at +0x48) each frame until the prompt opens fixed
    that. The prompt then ignored his A at 25,734, with the placement running through
    it or stopped at 25,711 (one run sailed only at 28,191, on a later press). Mashing A
    found the first one taken at 25,758, so the pad's A and everything after it move
    +24. The world map then opened at 25,796 (his 25,757), but the ship's path matched
    his to the unit at +24, and every route change from the Vortex on came 24 frames
    after his.
  - With the chain written, the follow still lost him at 2,979, in the room with the
    map table. His one A at the cabinet (2,876) starts a script there: the cabinet
    swings open and walks him through (no stick from 2,881). In Dolphin that A did
    nothing, and 50 frames of A at the same spot did nothing either. The flag block
    (`lbl_80310B3C`, 854 words) was identical in both at 2,870, so it wasn't the story.
    It was the follow camera (`lbl_80302F18`). Its "player has stopped" mode (+0x08 = 2)
    came at 2,822 in the port and 2,824 in Dolphin, and Vyse stopped facing 8 degrees
    apart (+0x3C 0x4B67 against 0x5110), because the follower turned him only when he
    was more than 0.3 units off. The stick is camera-relative, so the same stick (-127,
    33 at 2,869) moved the port's Vyse -0.6 in x and Dolphin's +0.5. He reached the
    cabinet at another angle and was pushed out of it to x -53.9 instead of -54.8, out
    of reach of the A. `replay --follow-gap 0` places him, and turns him, every frame;
    with that and A pressed every 4 frames from 2,878 to 2,930 in Dolphin's copy of the
    pad, the door opened (room change at shift +25). Neither alone did.
  - The field camera reacts to the follower's writes: with `--follow-gap 0` it sat
    right behind Vyse at 2,836, where the port's showed the cabinet from across the
    room. A follow can't judge the port's field camera; compare cameras only on
    stretches where the follower writes nothing.

- **A Dolphin follow that stops in a battle may be its own cheat, not the game; know
  how to tell before retrying.** Following session 37 in Dolphin (2026-11-17, `replay
  --follow --sync --easy-battles` from a state at port frame 33,000) stopped three times
  in the soldiers' fight on deck (event `0x26`), at Dolphin frames 34,565, 34,603 and
  34,471: the replay sat in a socket read, Dolphin's CPU thread kept running JIT code
  (a `sample` showed it in its frame-pacing sleep), but the frame count never moved, so
  the pause it waited for never came. Twice the frame matched (port frame 33,601) and
  the third run, with `--cast` driving the turns, stopped earlier, so neither load nor
  the recording's presses were the cause. The automation socket then refused new
  connections and the Dolphin had to be stopped (one aborted on its way out). Without
  `--easy-battles` (`--invincible-from`: party held, the enemies' HP untouched) the same
  stretch ran on, but the fight then lasted more than 6,000 frames, and the sync gave up
  and jumped. Signs to check first: the follow's log quiet, `ps` showing the replay at 0%
  CPU, and the last capture mid-battle. Holding every enemy at 1 HP every 30 frames is
  what this fight did not survive; one write of HP 1 early in the fight did not end it
  either. The ship battles were left uncompared.
  **The cause, found later that day:** the game in Dolphin loops in the enemy AI, and
  the follow waits on a frame that never comes. Dolphin's emulation frame count kept
  climbing (90,067, 90,368, 90,668 over 5 s waits) while its game frame count stayed at
  34,600 (port 33,639), so the game ran without polling the pad. The pauses landed in
  `battle_ai_assign_enemy_command` (0x8008A424, return address 0x8008A514) calling
  `battle_ai_hp_is_full` (0x8008B9C8) for slot 4. A dump of the members (`oracle.py`
  now prints one when the game stops polling) showed every enemy record blank: HP 0 of
  0, flags `0x8000`, a config at 0x80EB2660 whose 64 program steps are all zero.
  `battle_slot_is_able` skips only flags 0x2100 and the decide pass (fn_80070C18) only
  0x6500, so the blank slot is asked for a move. Its step 0 is {test 0 "HP equals the
  maximum", next 0}: 0 equals 0, so it jumps to step next − 1 = −1, which also reads
  zeros, and it loops forever. Two tooling faults were in the way too. The replay had
  been giving the fight the seeds of port frames 3,241 and 4,084: it hands seeds out in
  order, and the state at 33,000 carried a count that missed stops had left behind (it
  now matches them by port frame). And when Dolphin's fight ended 400 frames before the
  port's, the replay waited for the port's end forever (a battle's end now matches the
  next one at any distance). With the battle's own seed (`cfd72809`) the loop still
  came at the same frame, so the seed doesn't cause it. `--easy-battles`' enemy at 1 HP
  is the likely cause, since the fight runs on without it; whether retail can reach a
  blank record that acts without the cheat is not known. `replay --unstick-ai` writes
  an exit step (command 0x226, which becomes 3, what the decide pass gives every enemy
  once none is left) where the loop reads, and the follow went on to the ship battles.

- **Drive a Dolphin battle by the ring's state, never by recorded presses or fixed
  frames.** Three replays of the s35 session (2026-11-16) failed at the deck battle
  before the battle under test: recorded presses missed Dolphin's rings, so its battle
  ran about 450 frames longer and the results screen's presses landed inside it (the
  sync gave up waiting after 240 frames); then a single A chose Attack but never
  confirmed the target (ring state 4); then the first A in the frame a ring opened was
  dropped. `oracle.py replay --cast` now presses by the ring's state and cursor
  (docs/spell-tests.md, "Dolphin") and waits up to 6000 frames for a battle's end;
  the fourth replay went through the deck battle, its results and the sailing, and
  played every guard turn of the next battle.
- **Replay a recorded session with its own arguments, `--no-encounters` included, even
  when a new mode takes over later.** The live battles test (2026-11-16) replayed
  card35's `pad35.txt`, cut at frame 12100, with `--live-battles --sparring-from 12114`
  but without the session's `args35` (`--easy-battles --no-encounters`). Encounters
  were on, so at frame 4364 the replay met a random battle the session never had (four
  plants); `--live-battles` took it over with the controller still on the replayed
  pad, an enemy called allies, and the run froze there, never reaching the deck. The
  log said "live battle starts" at 4364 rather than about 12328, which is how it was
  found. Adding `--no-encounters` put the run on the deck at 12328 every time. The
  same goes for any flag a recorded session ran with: the pad only replays the same
  game with the same switches.
- **When a battle hangs with nothing in the air, trace what the characters wait for,
  not the scheduler.** The classic game's waits assume its own order of play: a hit
  reaction waits for its striker's action to end (`battle_input_selected_object_ready`
  on the state's +0x48), a swing's effect waits for its target to react before it lets
  its MLD files go, and `battle_resources_ready` (so every next action and bell) waits
  for every MLD file. The light hits' second pass (2026-11-16) hung three times so: two
  reactions waiting for each other (Vyse for the deck enemy, the enemy for Vyse) held
  the enemy's next Burst in phase 4 for good, and an effect of Enrique's second swing
  whose blow started no reaction held two MLD files, so the s35-sail battle's queue
  never moved; and a swing left in the motion record of a character staggered in its
  tail was played when the reaction ended, inside a scene, where its hit set off the
  game's own counter, whose bit in `lbl_80347378` nothing cleared. Releasing the motion record, the first guess four times over, changed
  nothing; a per-character trace of +0xEC, +0x134, the event handler's step and +0x48,
  and the return addresses of the MLD reference calls, found them. Case:
  [lessons/live-battle-stalls.md](lessons/live-battle-stalls.md).
- **`--capture` writes the game's picture before the ImGui overlay is drawn.** The live
  battle's debug panel and wind-up banners are ImGui windows, and none of them is in a
  `--capture` PNG. Take those with `screencapture -l <window id>` from a run with
  `--window --pace-after-replay` (the live battles test's `shots.sh`, 2026-11-16).
- **An HP cheat changes which moves a battle's enemies get to make; reproduce a
  battle bug with the cheat off before blaming the game.** The s35-sail random battle
  (frame 15011) froze after a Tsurak called an ally in three runs that held every
  enemy at 9999 HP. Without the cheat a Tsurak (177 HP) dies on its own first attack
  (kind 3 move 1 costs the user about 225 HP), so it calls only if Call Allies is its
  very first move: 11 runs without it, the RNG varied by delaying Vyse's first Guard,
  never got one. Writing the command record instead (`lbl_80309174` + slot * 0x20:
  kind 12 at +0, the move at +6, for the frames between the enemies' choice and the
  caller's turn) reproduced the freeze with no HP write, and it was a port bug (the
  item "A void function's r3" below). Two more traps in the same runs: `sail N guard`
  presses LEFT and A on a blind 40-frame rhythm and in round 3 chose Attack for Vyse
  (use `cast`, which reads the ring), and one replay of `pad35.txt` started a new game
  at the title because its card folder was empty (the copy hadn't happened; check
  `ls "<dir>/USA/Card A"` before a run).
- **To see who a battle move hits, hold HP with one write, not a write every frame.**
  The area trace (`--trace-area`, 2026-11-16) reports each HP drop from the hook that
  `--sparring-from` refills HP in. In a four-enemy random battle the first run lost
  two enemies to one spell (sparring refills only an enemy that is still alive, and
  these had about 177 HP), so the second run wrote every enemy's HP to 9999 each
  frame, and its trace had no HP drops at all: the cheat's write lands before the
  hook reads the HP, so the hook never saw a drop. Writing HP and maximum HP once,
  just after the battle is set up, and leaving the refill to sparring gave both
  living enemies and visible drops ([spell-tests.md](spell-tests.md)).
- **Place the ship with `--cheat` lines on the player pointer to capture any part of the
  world map.** Day-night step 1 needed the same look in the Mid Ocean, near Valua and
  near Nasr at three heights, from one early save whose Little Jack can neither leave
  the Mid Ocean's walls nor pass ±150. Three lines a stop, `FIRST-LAST 32
  [0x80347450]+0x38 <x as a float's bits>` and the same for +0x3C (height) and +0x40,
  held for 240 frames, put the ship anywhere: terrain cells, sky, clouds and light caught
  up well inside that, and nine stops ran in one 5,265-frame run (2026-11-15,
  `build/day-night-step1/work/places.cheat`). Two things to know: such a run changes the
  game's state, so keep it out of anything compared for RNG or cards; and a region's own
  sample point can be the worst place to look at it (Valua's, (600, 5400), is solid
  storm dark at every height), so stop short of it, where the sky blends. Also, the world
  map presents 30 frames a second, so play time (`lbl_803474A0`) ticks every 30
  presented frames there, not 60.

- **Find what draws something by tracing the running game, not by reading which models
  a scene loads.** Day-night step 2 decided, from a static read, that the rock fields'
  small pebbles were part of the islands' terrain models (`fiel*a.mld`). It concluded
  they "must be drawn by another set-up", and left them. Step 3 traced the draw while
  the game ran, with the ship placed by a cheat at (1745, 40, 1746):
  - **skip probes.** Skipping `fn_802A49F4` (the direct strip draw) or `fn_80287610`
    (the bank-1 lit walker) removed the pebbles;
  - **a per-strip log** of the bank ambient and the attributes. It showed the pebble
    strips at ambient 808080 while the rocks had the tint.

  The coverage trace then named `fn_800DC828`, which is **fldAsterWall**: a route object
  that wraps its draw in a constant ambient of 1.0. The list of a099a's objects that
  step 2 checked does not name fldAsterWall, so one map file's object list is not the
  whole scene. The world-map page did know fldAsterWall as an object in the same scene
  as the storm walls, but had never said what it draws (2026-11-15, design doc Step 3
  results).

- **Request a battle by memory writes to compare an ordinary encounter with Dolphin.**
  Random battles don't reproduce in Dolphin by replay, so until now only boss fights
  were compared there. The request a script posts (`fn_800C1A34`) is five words, and
  the encounter scheduler serves it before every other check: `lbl_803473D0` = 0,
  `lbl_803473CC` = a formation of the map's `.enp`, `lbl_803473C8` = the zone's stage,
  `lbl_803473D8` = -1, then `lbl_803473D4` = 1. Five `--cheat` lines at one frame
  started formation 6 of route 116 at port frame 1150 with random battles off, and
  `oracle.py replay --cheat --sync` with the same file started it in Dolphin at its
  frame 1217 (the port's 1198; 2026-11-15, `build/roaming/dol2`). Adding
  `0x8030B7A9 = 0x64` gave a party-first start in both, and `0x8030B7A9 = 0` with
  `0x8030B7AA = 0x64` an enemies-first start. The two runs then agree on the group,
  the facings and who acts; they differ in board positions and in what the enemies
  choose, because the battle's random seed is not shared. A formation and a stage for
  a zone come from its `.ect` record; `--probe-battle` on the roaming branch reads
  them from memory.
- **To compare a late boss with Dolphin, post its request from one of the session's saves,
  in both games, rather than following the session to it.** Session 44 ran 314,000 frames,
  and a Dolphin follow of it runs at 1 to 10 frames a second on a loaded Mac: days, not
  hours. The final soak (2026-11-20, `build/req`, `build/dolreq` in the soak worktree)
  instead loaded the save Endymion made before each boss, alone on a card:
  - **Loading:** START at 600, 700 and 1,300, then A at 1,520, 1,700, 1,860 and 2,010.
  - **The request:** posted at 2,500 with the boss's own words. Read them from a guard run's
    watches on `0x803473C8` to `0x803473D8`.
  - **Following:** recorded the port's pad, position and random chain, and replayed them in
    Dolphin (`--follow-rng`, `--follow-gap 0`, `--cast`), watching the enemy command records
    (`0x80309174 + slot * 0x20`).

  The first runs held the party with `--invincible-from` and wrote the random state every
  frame through the fight, and the rounds parted after a few turns. With the full-phase
  method below the fights match round for round (see
  [game/soltis-and-the-end.md](game/soltis-and-the-end.md)).
- **To compare a boss's phases with Dolphin, let its HP fall through every phase while the
  party stands, and give Dolphin's chain to itself from the battle's start.** A guard run
  (the boss at full HP) only ever shows the first phase. The final soak's full-phase runs
  (2026-11-20, `build/fullreq.sh`, `build/fulldol.sh` in the soak worktree):
  - **The party:** `--sturdy-from` in both games (9999 HP, the enemies alone), with the
    autopilot's `attack-until` so every party turn is a plain Attack.
  - **The pace:** each party round should take 3 to 8% of the boss's maximum, so each 10%
    band gets two to four enemy decisions. Plain Attacks did that for Vigoro, the guardian
    and Galcian. The last battle's HP was halved, and the Hydra Elites' (1,759 each, a third
    gone per hit) set to ten times their own. The member's stat at +0x82, taken for attack
    power, made no measurable difference: 0x40 and 0x80 gave the Elites identical fights.
  - **The random chain:** the battle seed from the port (`--seeds`) and the port's state
    written until the battle starts (`--follow-rng-until`), then each game's own. Written
    every frame through the fight, the chain is the port's but Dolphin's turns, which come
    later, read it at other points.

  With that, Vigoro (22 rounds), the guardian (26) and the Hydra Elites (22 decisions) chose
  the same move at every round in both games, at the same HP.
- **Instant knock-outs get past a hold that only writes HP.** Ramirez and Galcian cast
  Eternum (magic 19), which sets a member's HP to 0 and runs `battle_member_retire_defeated`
  in the same call. The port's hold catches that inside the function
  (`skies_easy_battles_spare`); Dolphin's `--sturdy-from` wrote 9999 HP each frame and
  still lost the member, so the two fights parted from that round. Resistances at 100 (the
  member's +0x40 to +0x5E) didn't stop it. Patching the function's code in Dolphin (a
  branch to a cave that returned for slots 0 to 3) closed Dolphin at the first battle
  action: an A/B run without the patch passed the same frame. What works is a breakpoint
  at the function's entry that, for a party slot whose HP is 0, writes 9999 before the
  function reads it (`oracle.py replay --sturdy-from`, which needs `--seeds`). Ramirez in
  Dolphin then kept slot 3 up at port frame 9,573 and played on round for round.
- **A boss that heals faster than the party can hurt it needs an HP schedule, not more
  power.** At the party's levels (32 and 33) the Banes and Ramirez outhealed plain Attacks:
  Medicine Box, Lunar Blessing and Ramirez's regeneration put back more than a round took,
  and raising the party's stats (+0x82, +0x28, +0x80 at 999) didn't change that. Queueing
  S-moves through the autopilot landed on the wrong menus. Holding the boss's HP instead
  works: a cheat holds it at 95, 85 ... 15% of its maximum for 5,000 frames each, then at 1
  until the next hit kills (`build/sched_ramirez.txt`, `sched_banes.txt` for all four
  Banes enemies). A schedule ending at 2% let Ramirez regenerate out of the last band.
  Dolphin replays the same cheat file, but that does not give both games the same HP at
  every decision (next item).
- **A frame-timed HP schedule needs moving onto Dolphin's decision times.** Dolphin's battle
  turns run longer than the port's (its decisions about 1,560 frames later by the Banes'
  round 20, 2,410 by Ramirez's 30th), so a step at a fixed frame falls between other
  decisions there. The Banes matched in all four slots through round 19, then at round 20
  the port's decisions read the 35% step and Dolphin's the 25% one; the Banes choose by
  band, so the moves and the random draws parted. Ramirez's moves happened not to depend on
  the band, but from round 7 Dolphin read lower bands, and his last decision never came.
  `build/tools/remapsched.py` (soak worktree) rewrites the schedule for Dolphin: a step at
  port frame B, between the port's decisions k and k+1, goes the same fraction of the way
  between Dolphin's decisions k and k+1 (from a first Dolphin run), extrapolated past the
  last matched one. With it every decision of the port's read the same band in Dolphin
  (the Banes 105, Ramirez 31). The extrapolated last step holds a little longer, so Dolphin
  makes a few extra decisions at 5% before the end.
- **Stop writing the random state in a frame where the game draws nothing.** The Zelos
  ship battle draws 7 numbers a frame for its effects. With `--follow-rng-until 12960` in
  the middle of that, Dolphin came out one draw ahead (`--follow-rng-log` against the
  port's `--trace-rng`, stepping the chain `x * 0x41C64E6D + 0x3039` to count draws).
  The turn-1 cards still matched, but at port frame 14,700 the port's Yamato Spirit missed
  and Dolphin's hit for 5,560, and from there the hulls and the cards parted. The cause is
  the oracle's: Dolphin's frame starts part-way through the game's, so a write into a frame
  that draws lands between draws. Writing until 14,650 (a quiet stretch after the turn's
  pick) gave the port's miss in Dolphin too. Read the port's `rng.txt` for a run of equal
  states and stop there.
- **Writing the port's random state every frame can hand Dolphin the wrong one where its
  screens run late: check the party's stats before trusting a later battle.** With the
  writes ending in a quiet frame, Zelos's first three turns matched, but the hit after Quika
  did 6,820 in the port and 6,840 in Dolphin, on the same chain (checked frame by frame to
  21,400). A temporary trace of `ship_card_damage_roll` gave the port's power for that hit as
  315: the skill's 188 plus Aika's attack (`lbl_8030B4D4` + 0x78 + 0x48) of 127. Dolphin's
  saved state had 128. Her attack came from the level-ups after Ramirez's battle
  (`party_member_set_experience`, two draws a stat): the port rolled them at port frame
  5,553 from state `7c981c3d`, and Dolphin's results screen ran 8 frames later, by which
  time the replay had written the port's state after them (`40fc7d1d`, 32 draws on). Four
  members came out a point or two off. The port's own roll for Aika was 127.30, so the
  arithmetic was never in question. The comparison went on with the port's stats written
  into Dolphin at 12,900 (`build/full/zelos/cheat_dol.txt` in the soak worktree). Before
  comparing a battle that comes after a level-up in a followed replay, read the party's
  stats (`lbl_8030B7F4` + member * 0x5C + 0x3A, five halfwords) in both games. With them
  written in, the hit was 6,820 in Dolphin too and the hull matched (220,850 after turn 3).
- **A scene that runs late in Dolphin leaves it short of the draws a per-frame effect
  makes: re-sync the random state at each turn.** With the stats fixed, Zelos's cards and
  hull matched for five turns, then Dolphin's sixth hit 5,250 harder. `--follow-rng-log`
  against the port's `rng.txt` showed the chain the same at every quiet frame to 31,157.
  At 31,159 the port starts an effect that draws 7 numbers a frame, in the scene between
  rounds (Aika: what should we do next?). Dolphin drew nothing for 7 more frames, then
  the same 7 a frame, 48 draws behind. The turn starts by the clock (every 3,600 frames
  here), so both left the scene at port frame 32,336, Dolphin 46 draws short, and turn 6's
  rolls came from other numbers. The captures show why: at 30,900 and 31,200 Dolphin's
  camera is a few frames behind the port's in the same scene, with no draw to mark it.
  Dolphin's game lagged there (the port's faster loads, or a frame the console drops), not
  a decision of the port's.

  A re-sync at the first quiet frame after the turn (`--follow-rng-at 32338`) came too
  late. The round's rolls are made in the same frame the effect ends (32,336), before any
  quiet frame: turn 6 still parted (the port's Yamato Spirit 5,040 and its torpedo a miss,
  Dolphin's 4,900 and a 2,690 hit). A temporary trace of `ship_card_damage_roll` in the
  port (its arguments and rand's state at entry) against `--trace-break 80146BF4` in
  Dolphin showed the same inputs at every roll (Yamato: power 424, defence 300, factor 9),
  and the same state at all 24 rolls to turn 5's last, then another at turn 6's first.
  `oracle.py replay --rng-break 80146BF4 FILE` writes the port's state at each roll's
  entry instead, from the port trace's list of frames and states. For a frame-start write
  (`--follow-rng-until`, `--follow-rng-at`), the draws must come after a quiet frame.

  The rolls alone weren't enough: the hull then matched turn by turn, but Zelos's own card
  picks (`ship_enemy_fill_play_record`, 0x80143734) drew from Dolphin's drifted chain at
  the turn's start. Re-syncing the picks too broke the hull, because the miss roll
  (`ship_roll_card_miss`, 0x80145E0C) runs before each damage roll on Dolphin's own numbers:
  a miss in one game and a hit in the other shifts the roll queue. Every function in the
  turn's logic that draws needs its own `--rng-break` (the party's play 0x80143928 and the
  clash score 0x80147CC8 as well).
- **Pair `--rng-break` writes with the same actor's call: Dolphin resolves a round's actions
  in another order.** The last battle parted at round 15 (the port's Destruction, Dolphin's
  Silver Binds, at the same 33% HP); round 14 was the fight's first Silver Nightmare, whose
  effect draws per frame. A write at each enemy decision (`battle_ai_assign_enemy_command`,
  0x8008A424) put rounds 15 and 16 back, but by round 17 the HP read 28.0% in the port and
  27.9% in Dolphin: the party's Attacks still rolled from Dolphin's chain. Every Attack and
  boss move goes through `battle_attack_power_and_hit` (0x80010A40), 227 calls in the fight,
  but written in sequence they made the HP part from round 3: in the port, member 2's
  Attack and the boss's attack resolve in the same frame (3,827), and in Dolphin 136 frames
  apart, the other way round. The state file takes a third column, the call's r3 (the
  attacker, or the deciding slot), and each write goes to that actor's next call.
  With both, the last battle's first 18 decisions matched, through the round 15 that had
  parted. Zelos needed the same pairing (`ADDRESS:rN` names the register that holds the
  actor: the damage roll's index is r6, the miss roll's and the enemy play's r4) and one
  thing more: a call the port made and Dolphin didn't (the party's clash score, when its
  card resolves later) left that call's state at the front of the queue, so every later
  call took the state one before its own. By Zelos's third turn after the writes began,
  each write was a whole turn behind and the hull read 155,300 in Dolphin against the
  port's 150,330. `--rng-break-window 100` drops a state once Dolphin is that many port
  frames past it; with it the hull stayed within 120 of the port's (the rest was the two
  harness faults in the next item).
- **Keep a frame's `--rng-break` states in the trace's order, and check every breakpoint
  call was seen.** Two harness faults looked like the games parting. The loader sorted
  each list as (frame, state, actor), so a frame's entries went in order of state value:
  on Zelos's slot-2 turn (port frame 33,758) the enemy's cannon and the party's card both
  roll with index 2, and the cannon got the card's state (36cb61e1 for 9a7e795c): Zelos
  took 4,040 in Dolphin and 4,080 in the port. Then the stops: Dolphin's `resume` only
  asks the CPU thread to go, and a status read straight after still showed the stop just
  handled, so the replay loop took the game for paused and its next `resume` let the next
  stop (a second call in the frame) go by unseen. Zelos's long run showed one miss roll a
  turn where the port makes two and no clash on slot 0's turns, yet a probe with two more
  breakpoints (`fn_80144CE4`, `fn_8015C1E4`) saw every call, each at the port's state; in
  the last battle the boss's attack at port frame 8,115 (in the frame of member 0's
  Attack) went unseen, every boss write after it took the one before its own, and the
  party's 16 identical hits ended with a 58 in Dolphin where the port missed. Retail made
  the same calls as the port throughout: before blaming the port, count each function's
  breakpoint hits per frame against the port's trace. The loader now sorts by frame
  only, and a handled stop waits until Dolphin has left it (`resume_stop`). That alone
  didn't stop the misses: the next Zelos run still lost the enemy's slot 2 and 3 plays on
  turn 5 and parted at turn 2, and a different set each run, so some stops never reach
  the harness as breakpoint stops at all (races inside Dolphin, found and fixed in the next
  item). What held the pairing was matching by state: when a stop comes and
  Dolphin's chain already holds one of that actor's listed states, that entry is this
  call and the actor's entries before it were calls not seen (the log says so). With it,
  the last battle matched all 41 decisions at the same HP down to its end, and Zelos's
  hull the port's for 12 hits more, until Dolphin's party played another card (a power of
  225 at the port's own random state, where the port's card had 285): the replayed pad, in
  a turn whose stops had mostly gone unseen.

  The fourth word, `0x803473D8`, only chooses the transition into the battle (the
  selection `field_mode_machine` passes to `encounter_transition_step_cleared`). The game
  posts -1 for Vigoro and Galcian, 1 for the Hydra Elites and 2 for the Banes. The first
  request runs posted 0, which changes only the wipe, not the enemies.
- **Count a breakpoint's stops against Dolphin's own hit counter before trusting a
  pairing.** The Dolphin AI build let breakpoint stops go by unannounced: a status read or
  memory read while the game ran holds `PauseAndLock`, and a breakpoint hit inside it (or
  just before it) stopped the CPU without publishing a pause event, so the harness saw
  "paused" with the previous stop's details and resumed past it. Three smaller races
  joined it ("paused" before the report, an explicit pause relabelling a breakpoint's
  event, JIT blocks compiled in a pause window without their checks). `oracle.py
  breakcheck 8025ECC4` in the Zelos battle saw 53 of 3,254 rand stops on the old build and
  3,000 of 3,000 (and 30,000 of 30,000) on the fixed one; the last battle's replay from
  frame 20,000 lost the same three states as the soak's run on the old build and none on
  the fixed one. The stress test also found a hang upstream Dolphin shares (stepping off a
  breakpoint wrote Running over a lock's Stepping). `get_status` now returns
  `pause_generation`, and `resume` takes it to refuse resuming past an unseen stop:
  [lessons/dolphin-unseen-stops.md](lessons/dolphin-unseen-stops.md).
- **`oracle.py replay --sync` takes every `?` watch in the port's log as a sync word.** The
  request runs above add watches on the enemy command records, which change at each
  enemy's turn. Given the port's whole log, Dolphin's replay waited for those words to
  reach the port's values at the port's frames, and stopped following once the turns
  drifted. Filter the extra watches out of the log passed to `--sync` (`grep -v` on their
  addresses into `sync.log`), and restart Dolphin before the next replay.
- **A pad replayed from a mid-session save drifts at every battle's end: re-time it there.**
  To compare the ending with Dolphin, the final soak replayed session 44 from Endymion's
  save at 264,734, his pad cut at that frame and moved to follow the load. The replay fell
  behind at the first battle (Ramirez): battles started from a fresh load ended at other
  frames than in the session, so every later press landed early, and the replay stalled in
  Zelos's ship battle (route `0x223`). The fix was to shift the pad piecewise at each
  battle's end, checking each shift by running to the next battle (`build/end44/retime.py`,
  `iter.sh`): −393 frames from the load's frame 5,955, −441 from 6,220 and −1,610 from
  27,523. With those shifts the port met Ramirez at 4,627, Zelos at 12,932, the last battle
  at 25,000, the credits (`0x803475CC` = 9) at 39,789, and the title screen at 50,039.
  The same holds for a whole session's pad when a fix changes how a battle plays. After
  e30bf5dd (2026-11-17: the ship battles' enemy AI rules read in host order) every record
  of `s35` walked into route 35 at 36,056 and never met the second ship battle. Bisecting
  builds from 6919bd84 and replaying each to frame 42,000 found it: e30bf5dd's parent
  follows `pos35.txt` throughout, e30bf5dd parts from it at 31,530 (after the last press
  of the route 524 battle, which now ends at 33,056 instead of 32,888), and later commits
  replay identically to it. Retail agrees with the fix (Dolphin runs of 524), so the pad
  was stale, not the build. `pad35-r1.txt` shifts it +168 from recorded frame 32,888,
  −493 from 42,248 and −234 from 53,843 (dropping 40 lines that would land out of order),
  and positions agree with `pos35.txt` again from 42,800 to the end. The other pads
  recorded before e30bf5dd, checked the same way on e7dd7240: pad36 (no ship battle)
  replays whole with no parting from `pos36.txt`. pad37 parts at 42,893 in the Draco
  (route 530), which ends 64 frames sooner (44,126), but the scene after it waits for the
  next A, so positions agree again from 46,659 with no shift. Bluheim (531) ends 495
  frames later (53,281), in a gap between presses; `pad37-r1.txt` shifts every line from
  recorded frame 52,786 by +495 and then follows `pos37.txt` to the world map at 69,592
  (replay to 70,200). A battle that ends sooner before a wait for a press needs no shift;
  one that ends later always does.
- **When a change makes 2D art look wrong, capture the build from before the change at
  the same frame first, and read the shape of the error before naming a cause.** Found on
  2026-11-15 while pinning the field battle's HUD to the edges of a `--widescreen` frame.
  The action banner ("Attack", opening replay frame 10570) came out wider at 16:9 and
  21:9, its letters spaced apart at their own size. The first guess blamed the target
  box's pin (`fn_8002A574`, nearest side), and a narrower rule for it changed nothing.
  The pre-pin build drew the banner at its 4:3 width, so the pins did it; and the shape
  (end caps moved apart, glyphs kept their size, gaps grew) is the gauge's span pin,
  which moves each vertex by its own share of the bar, not a side pin, which moves a
  whole piece. The gauge task (`fn_80027C04`, game/battle/party_hud.c) draws the banner
  itself while an action is named (case 3 of its switch on `fn_80028B90`:
  the text at x 0xE0 and sprite group 0x67). Drawing that part unpinned fixed it. A pin
  covers everything a drawer draws, so read the drawer for centred pieces before
  pinning it.
- **Run each claim of a design once before building on it.** The roaming enemies
  design was written from the code alone. One evening of runs (2026-11-15,
  [step 0 results](design/roaming-enemies.md#step-0-results)) confirmed its main
  claims and corrected three. `lbl_8034736A`, taken for the battle's outcome, stayed 0
  through wins and escapes and became 2 only on a loss; the outcome is the last value
  of the phase word `lbl_8034733C` (7 a win, 9 an escape, 8 a loss). The two start-mode
  debug bytes "nothing writes" are set back to 0xFF by the game nine frames before the
  field mode returns after every battle (a watch on them under a `FRAME+` write logged
  0xFF, then the rewrite). And the record's texture list the battle prefers
  (`fn_80074E2C`) is not the list a model's polygons index (below). Each took one
  `--cheat` watch line or one log line to see.
- **A host task that draws in the field must end before the field's teardown.** When a
  battle starts, `fn_80101828`'s state 11 calls `fn_80101158`, which resets the texture
  cache (`fn_802280D4`), and then runs the task pass (`fn_8022642C`) three more times.
  The game's own tasks are flagged dead before that (the player's task read 0x49); a
  task the port added under the player's task was not, drew in one of those passes, and
  stopped in
  `fn_8029D0F4` on a null texture binding (the crash report's stack: the probe's task,
  `fn_8022642C`, `fn_80101828` line 468). Ending the task when its parent has flag
  0x40 or the field's state (`lbl_80311AD4 + 0x18`) is 11, as the sky fish end with
  their school, fixed it: 150 draws, then the battle, then the field again with every
  heap where it was (`build/roaming/m4c`). Nothing needs freeing by hand: each mode's
  start resets the task list and the tracked allocations.
- **Wait out a battle until the player has free control, not until the battle mode
  ends.** The results screens after a win run in main mode 6, the field's mode, before
  the field is loaded. Roaming enemies step 1's first loop run (2026-11-15, route 116,
  session 31) had an autopilot `fight` step that pressed A only while `lbl_803475CC` was
  7: the battle mode ended at 2895, the run then sat on the "Noxi was learned!" page for
  10,000 frames until session 31's own recorded presses reached it, and the next step
  timed out. A capture at 3300, 3700 and 4100 showed the same page; a log of the main
  mode showed 7 -> 6 at 2895 with no other mode between. `fight` now presses A from the
  battle's start until the player actor is back with `lbl_803473EC` clear for 30 frames;
  the field was back 211 frames after the win.
- **Choose a model's run cycle from consecutive frames, not two stills.** Roaming enemies
  needed the idle and run motions of the five enemy kinds on route 116. A sheet of two
  stills per motion (28 to 33 motions a kind) told nothing: most of an enemy's motions
  are the same stance with a weapon in another place. Filming motions 0, 1 and 2 every
  3 frames, cropped to the model, did: in MB103 and MB104 motion 1 is a flinch and
  motion 2 holds the weapon across the body and bobs, the run, as in MB102 (step 0);
  MB075's motion 2 moves its legs; MB099 has none that walks, and slides in its idle
  (`build/roaming1/keep/` on the step 1 branch's worktree). Motion 0 was the idle in
  all five.
- **Judge an effect that changes every frame from the values that drive it, not from
  pictures taken at the "same" frame.** Session 39's Dolthstra (Glacia, formation 9,
  2026-11-18): captures every 30 frames of Quake's wind-up showed Dolphin's whole room
  pink and red where the port's was its normal blue and white, which looked like a
  missing point light. Captures every 5 frames showed the port flashing the room pink,
  white and yellow too, out of step with Dolphin. Watching the first light bank
  (`lbl_80344DE0`, lights 2 and 4) in both settled it: the same colours in the same
  order, one step a frame round a twelve-frame cycle (orange, pink, pale pink, red),
  starting at port frame 3,055 and at 3,076 in Dolphin's replay, whose battle starts 18
  frames later. Three frames of drift are a quarter of the cycle, so a picture of each
  side lands on another colour. Not a bug; `docs/game/glacia.md` has the effect. Also
  seen: the port's `?` watch reads a byte array (the light's `color[4]`) as a host-order
  word, so its value prints byte-reversed against Dolphin's (`0xFF004C80` against
  `0x804C00FF`); compare such fields byte by byte.
- **A soak with no battles has a cause in the game's state before it is a bug: log the
  encounter words and see which gate holds.** Session 40's world-map sail soaks
  (2026-11-18, frame 31,100 on) met no battle in 20,000 frames where session 38's met
  six. The encounter counter (`lbl_80346D28`) went to 1 and stayed there; the world-map
  zone (`lbl_80346CD4`) and area (`lbl_80346CD8`) dropped from 2 and 8 to 0 at frame
  31,295, as the ship's y passed between 21 and 180. The autopilot's `sail` held R,
  which climbs, and the upper sky's band of the zone grid reads zone 0: the game's own
  rule (high above or deep below the clouds there are no random battles, as Endymion
  pointed out). Endymion's sailing at y about -90 met a battle at 32,205 with the same
  build. `sail` now keeps the altitude it starts at. Two wrong turns on the way: a
  replay without `--easy-battles` stayed in Glacia's boss fight, so every word watched
  "on the world map" was really the battle's; and a watch on a pointer symbol
  (`lbl_803474BC`, `lbl_80347450`) stops the run, since the port keeps those as host
  pointers.
- **On the world map, pick a soak's start by the world zone (`lbl_80346CD4`), not the
  probe's byte.** Session 41's first two sails (2026-11-19, from 28,400 and 112,000) and
  a third from 107,000 met no battle in 20,000 frames each, though `soak.py zones` had
  listed "zone 6" and "zone 2" there. The list read the ground probe's byte
  (`0x8034740E`), which keeps changing over the sky but which the scheduler ignores on
  route 0x63; it reads `lbl_80346CD4`, the ambience task's zone from the altitude grid.
  A run with that word watched showed it 2 for 980 frames (25,851 to 26,832) and 0
  after: Endymion had climbed to y = 236 at 26,832 (`pos41.txt`), the upper sky, and
  stayed there; at 107,000 he was just out of the Deep Sky, low over the lower sky's
  cloud sea. The sail from 125,200, where he flew between the two, met six battles.
  `soak.py zones` now lists the world zone on the world map.
- **A soak test needs random battles on, and free control where it starts.** Sessions
  are recorded with random battles off, so a soak that only replays a session meets
  its scripted battles and nothing else. Session 30's first soaks (2026-11-09) ran
  with `--encounters-from` but one still met no battles: at the start frame (95,000)
  Endymion's replay had left the save screen open, and `roam`, which presses A every
  40 frames without control, saved to slot A over and over for 20,000 frames (every
  capture from 95,000 to 114,800 was the save screen; the mode word 0x803475CC never
  left 6). Closing menus with three `press B 4` / `wait 30` steps first gave 8 battles
  there, and 6, 3 and 3 in the three other stretches. A trace run of the same session
  with `--card-dir` pointing at the card's `USA` folder instead of the folder holding
  it started without the save and went elsewhere from frame 3,099 (the first load
  ended at 3,099, not 3,273). `tools/soak/soak.py report` now fails a soak with no
  battles, and the `soak-test` skill (docs/soak-tests.md) does both steps.
- **The game thread must never write to the console itself.** A write to a terminal
  blocks while the terminal isn't reading. Endymion's paced session hung for about 30
  seconds on the save screen's loading bar (2026-10-09, play.sh, pad7). A `sample`
  loop running beside the session caught every sample from 14:09:44 to 14:10:11 in one
  stack: `fn_80101828`, `fn_8022642C`, `fn_801A2D60`, `fn_801A388C`, `CARDGetStatus`
  (aurora card.cpp:648), `log_callback` (main.c), `fprintf`, `__write_nocancel`. The
  save screen asks for the status of all 127 directory entries and aurora logs an
  error for each empty one: 2,667 of a pad6 replay log's 3,904 lines. Every log line
  was also flushed on its own (`skies_vlog`'s `fflush`, stderr unbuffered). Background
  replays never showed it because run.py logs to a file. The fix queues lines for a
  writer thread (log.c, `skies_console_write`), drops and counts them when the queue
  is full, and filters the empty-entry error. Checked by running a 9,000-frame replay
  with stdout piped into a process that never reads: it finished in 40 s. The earlier
  long loads with a beachball in the same sessions are probably the same thing (the
  loader logs two DEBUG lines per texture archive and model), inferred, not caught in
  a sample.
- **Press a real key and a real controller before calling input done.** Every run for
  five days drove the game through `--press`, which adds buttons inside the PADRead
  adapter, so nobody noticed the keyboard did nothing. Aurora reads keys only once the
  app sets key bindings (or the player saved `keyboard_bindings.dat`); the port set
  none. The owner found it on 2026-10-07 by asking to try the keyboard. Controller 1
  now gets Dolphin's default layout when no bindings are saved (`src/sdk/pad.c`).
- **A FATAL ends with a clean-looking shutdown.** `skies_log(FATAL)` exits through
  aurora's normal teardown ("Device lost: Device was destroyed"), so a run that stops on
  a FATAL looks finished. Grep every run log for `FATAL` and `AddressSanitizer` before
  calling it clean, and confirm the run reached its frame count from a positive signal
  (the last frame number, the exit status). PR #13 reported a New Game run as 24,000
  frames with no ASan report: its summary grep missed the FATAL line, and the run had
  stopped at Vyse's battle model (`/BCHARA/MA000.MLD`).
- **Battles vary between runs, except under `--fast`.** The battle RNG is seeded from
  `OSGetTick` (fn_8000A118 state 1), so two real-time runs of the same press script can
  take different battle paths and hit different code. `--fast` runs on a virtual clock
  from a fixed start, and its game state repeats exactly; use it for scripted
  validation, and a real-time run when timing against the host matters. A capture can
  still differ by a pixel or two from GPU-side races.
- **Under `--fast` a save's date stamp is session time, so checkpoints don't sort by real
  age.** The save menu's "newest save" (retail's load-list cursor, `--save-files`'
  opening page) compares the date `date_stamp_now` writes into the save from `OSGetTime`,
  which `--fast` runs from 2003-01-01 00:00 UTC each session. On 2026-11-20 the second
  save menu of a run opened on page 1 although it had just saved `SA_LEGENDS.007`: the
  balcony checkpoint `.000`, written about 14:45 minutes into its own route, is stamped
  2002-12-31 16:14:45 local, later than `.007`'s 16:01:34, written 1:34 in. Found by
  reading the stamps (`.gci` +0x40 + 0x1440 + 0x31F2, a halfword year then bytes). To
  test "newest" deterministically, give the later save the later in-session stamp (copy a
  late checkpoint into the slot that should win); real play stamps real time.
- **Under load, `--fast` captures are not all repeatable: compare pixels, with a noise
  allowance, and check a mismatch on the same binary twice.** The replay suite's first
  records (2026-11-14, docs/regress.md) ran the same commit twice, on two builds, with
  other runs alongside. The RNG traces were byte-identical every time, but captures
  differed in two ways. GPU noise: opening frame 21500 (a random battle starting) gave
  three images in four runs, two pixels one level apart; s35-sail 16500 and 18000 the
  same. A torch: shop frame 2310, in Pirate Isle's hideout corridor (the
  `hideout-shop.ap` walk), showed another cell of the torch's flame animation in one of
  three runs started together (2,018 pixels, up to 128 levels); frames 2220 to 2300 and
  2320 to 2400 matched. Alone, three runs matched at every frame. So something in that
  flame steps by host time or by thread timing, not by the virtual clock; not traced
  yet. Found by recording a session with captures every 10 frames in three parallel
  runs and hashing the decoded pixels. Earlier, a check with `ImageChops.difference`
  on RGBA images had called the GPU-noise frames identical: `getbbox()` on an RGBA
  image looks at the alpha channel only, so convert to RGB first.
- **Aurora skips a draw whose pipeline is still compiling.** GX pipelines resolve at
  normal priority: the first frames that use a new one draw without it, for as long as
  the compile thread takes, so a capture depends on the host's speed. `--fast` drains
  the FIFO and waits for `aurora_get_stats()->queuedPipelines` to reach 0 before each
  frame ends.
- **Under `--fast`, anything another thread finishes must be waited for at its virtual
  time.** DVD reads finish on aurora's worker; their completions are booked for the
  drive's time (decision 0015), so the delivery waits until the worker has queued every
  read due by the virtual now (`skies_dvd_settle`). Aurora's drive also reports busy for
  a moment after it has queued a completion; the port's drive is idle once every booked
  read has been delivered.
- **Rerun a reported difference on the current tree before tracing it.** The pod
  launch's "yellow streaks across the pod" came from a comparison at 64054b6. There
  the flak trail's emitter never moved (its position stuck near the camera, its
  velocity zero); on HEAD, after decision 0013's widen commit, it flew, and only the
  colour was still wrong.
- **One Dolphin per socket.** A second instance started on the same socket path leaves
  both running, and breakpoints then seem not to fire.
- **Drive a Dolphin battle by its menus, not by the port's recorded presses.** The
  spell tests (2026-11-14) replayed the port's pad recording into a sparring battle;
  within the first round Dolphin's actions played in another order, its next command
  rings opened at other frames, and the presses landed mid-action. `oracle.py replay
  --cast <autopilot file>` reads the ring task (`lbl_80347318`, state at +0x19) and the
  turn's slot (`lbl_80347330`) from Dolphin's memory and plays each member's queue when
  its ring opens, as the port's `cast` does. Compare the two runs round by round from
  each one's logged cast frames ([spell-tests.md](spell-tests.md)).
- **A failed memory read is "no change", never a state.** The first `--cast` run skipped
  Aika's turn 8 frames in: a read that failed came back as -1, which looked like the ring
  leaving state 3, so the caster ended the turn. It now keeps the current keys on a
  failed read and logs each ring-state change during a turn.
- **Unlock only what the game could have given.** Setting all 24 S-move bits on every
  member crashed the port (SIGBUS in fn_80005B9C, a heap block's header): the battle
  S-move list (fn_8007BC6C) holds eight entries and checks neither owner nor count, so
  the rest ran past the 0x88-byte record. Each member now gets only its own S-moves
  (owner at `lbl_802C4BF0` + id * 0x30 + 0x17). In the same tests the silver Eterni,
  Eternes and Eternum kill outright and end a sparring battle that otherwise never ends,
  so they go last, one a round; a run that cast Eternum mid-script lost every cast after.
- **A Dolphin replay that "hangs" may be the game on its fatal screen.** Session 35's
  replays stopped every time a moment into the Tenkou Spellship intro (port ~40400).
  The replay sat in `wait_frames`: emulation ran on, but the presented frame count stood
  still, because the game was in `fn_80234540` (OSFatal's draw) and then `PPCHalt` with
  "DVDReadAsync(): specified area is out of the file". Its stack showed the streamed
  loader `fn_801C6C7C` called with an owner pointing at an NJTL texture-list chunk while
  `tf041910.gvr` loaded: Dolphin's heap was already wrong. The port, given the same
  inputs, never made the read (a check added to `fn_8023AB88` logs one); Dolphin from a
  checkpoint with plain button presses fought the battle fine. `oracle.py replay` now
  names an OSFatal when it stops there, and `--save-state`/`--resume` checkpoints let a
  replay skip a stretch Dolphin can't follow (session 35 resumed after Tenkou with the
  sync state written by hand, and stayed in sync to Irnagun).
- **Watch a long replay from the turn that started it.** Background watchers die when
  the session's process restarts between messages, so a run nobody checks can sit
  stuck for hours (session 35's Tenkou replay sat a night on the fatal screen).
- **Align a pose difference by content, frame by frame, before tracing it.** Vyse
  "sitting lower" at port 11450 was a Dolphin frame 4 frames later, mid crouch-to-stand;
  at the best-matching frame (mean pixel difference 2.5) every actor's payload agrees:
  [docs/lessons/align-by-content.md](lessons/align-by-content.md).
- **Find a nondeterminism by bisecting state, not by guessing.** Hash MEM1 per frame,
  masking 8-byte windows that read as host pointers, then dump and diff the first frame
  that differs; watch the first differing address under lldb to name the writer. That
  found an override reading a host object at its retail offset: fn_800F1780 took a
  route path's count from +4, the high half of the path's host pointer, so particle
  lifetimes followed where the heap was mapped (ASLR). Runs under lldb, which turns
  ASLR off, still varied, so it does not pin the addresses.
- **A 3D scene that renders black behind the HUD is a NaN view matrix.** Nothing crashes
  or logs. Read the current matrix (`*lbl_80347EB4`) at a draw, then watch it and the
  camera body's eye/target to find who writes the NaN. A leader line or 2D marker that
  ends at the screen's corner (a projected NaN cast to 0) is the tell. In battle (PR
  #28) it was the camera's 62-entry aim-point table, which the units declared as bytes,
  read as big-endian floats; a survey found three more like it.
- **Compare a full-screen pass's output per channel against a run without it.** With
  `--cel-shade=lines` the Lower City Inn's outlines came out red while the battle's and
  the world map's were near-black. Per pixel, the field's line pixels kept the red
  channel exactly (off (79, 90, 88), lines (79, 24, 33)) and inked green and blue as
  expected; inking at `GXCopyDisp` instead inked all three, so something drew red back
  from a copy made before the ink. A backtrace of each `GXSetProjection`
  (`SKIES_CEL_TRACE_FRAME`) showed the frame's first 2D load came from the field's post
  pass `fn_801D1714`, which copies the red channel (`GX_CTF_R8`, `fn_802AB608`) before
  loading the 2D projection and composites it back (`fn_802AB460`). Fix: ink before a
  whole-frame colour `GXCopyTex` too (docs/cel-shading.md).
- **"Before the first 2D load" is not "after the 3D scene" in the field: look at each
  effect in a debug view of the pass's input.** With `--bloom` the battle's spells
  glowed but the Nasrad Inn's save crystal, as bright and as colourful, added nothing.
  The distance view (`SKIES_BLOOM_DEBUG=3`, which shows what the pass was given) had
  the room but no crystal: the pass ran before it was drawn. `SKIES_CEL_TRACE_FRAME`
  put the frame's first 2D load in the field's display-list pass `fn_801D1714`
  (from `fn_802AB608`, then its composite `fn_802ABB9C`); the crystal's lists
  (`fn_801D0F80`'s) then load the perspective projection again and draw, and only then
  does the HUD's 2D load (`fn_80291428`) come. The outlines never showed it because the
  crystal writes no depth or normals. Fix: after a whole-frame colour copy, wait until
  the pass's list count `lbl_80347274` is back to 0 before blooming (docs/bloom.md
  "When it runs").
- **Check a "wrong colour" against the background before hunting byte order.** The
  battle target panel and beam looked lavender next to Dolphin's orange, but they
  blend additively (render-state kinds 8/10: source alpha, one), and the port's battle
  camera faced the other way, so the panel lay over a blue deck emblem instead of
  wood. Their alpha pulses: the difference of two captures of a static scene is the
  source colour times the alpha step, whatever is behind it ((60, 36, 12) for
  0xFF9632), and the sign of each channel's change tells additive from alpha blending.
- **Conditional lldb watchpoints stall under ASan.** Evaluating the condition runs code
  in the target; use an unconditional watchpoint and read the memory in the driver
  script instead.
- **Don't edit a script while zsh is running it.** zsh reads scripts as it goes, so
  an edit mid-run shifts line offsets and garbles the rest of the run.
- **Aurora's SDK functions can't be replaced at link time when their object file is
  pulled in anyway.** OSTime.cpp also defines AuroraInitClock, which OSInit calls, so a
  port OSGetTime would be a duplicate symbol. The prelude renames the game's calls
  (`OSGetTime`, `OSGetTick`, like `DVDGetDriveStatus`) to the port's versions instead.
- **Step Dolphin a frame at a time and let it dump the frames; don't capture while
  paused.** `capture_framebuffer` on a frame-stepped (paused) Dolphin wedged the
  automation service every few hundred to few thousand frames, `timeout_ms` or not; only
  a kill and a reload got it back. Start Dolphin with `-C Main.Movie.DumpFrames=True -C
  Main.Movie.DumpFramesSilent=True -C GFX.Settings.DumpFramesAsImages=True` and drive it
  with `advance_frames` only. The dump counter does not restart on `load_state`: map it
  to frame numbers by matching one frame you have from another run. Also,
  `advance_frames(n)` with n > 1 can run past a breakpoint without stopping. Near a
  breakpoint you need, step one frame at a time.
- **Match every RNG seed, not just the battles'.** fn_80101264 reseeds `lbl_803469A8`
  from `OSGetTick` at every scene load (frames 367 and 1419 of the opening, then
  10948, 11267, 12797 and 18854 on the route), as fn_8000A118 does for each battle. Even
  with every seed matched, call counts drift, because the same per-frame pattern of
  calls starts a few frames later in the port. Count the calls since the seed in both
  (step the LCG) before you blame a random-looking difference on the seed.
- **Compare call rates with Dolphin using breakpoints that don't break.**
  `set_breakpoint(break_on_hit=false)` still counts `num_hits`, and lldb's `-G1`
  auto-continue counts hits in the port. Comparing the two showed MusyX doing a sound frame
  (fn_8028541C) for every AI DMA interrupt in Dolphin (2003 of 2003) but only for 61%
  of them in the port: `deliver_ai` runs a batch of DMA callbacks while the host DSP's
  resume is still queued as an interrupt, and MusyX folds each callback that finds the DSP
  busy into one deferred frame. Streams and sequences then run at about 0.6x speed.
- **Log every RNG call in both with log-only breakpoints, and turn off JIT branch
  following in Dolphin.** A `log_on_hit` breakpoint on rand's `blr` (0x8025ECE0) silently
  missed 338 of 875 calls over battle 1 until `-C Main.Core.JITFollowBranch=False`; check
  that each logged state steps (x * 0x41C64E6D + 0x3039) to the next:
  [docs/lessons/battle-rng-divergence.md](lessons/battle-rng-divergence.md).
- **Diff the RNG streams, then follow the first call that differs to a decision.** On
  Alfonso's ship the first difference was call #163, an extra camera height roll, which
  led to fn_8002EB4C reading its two reaction modes in host order; after the fix all
  1,138 calls match: [docs/lessons/battle-rng-divergence.md](lessons/battle-rng-divergence.md).
- **Before calling an AI difference a random roll, trace the roll's call on both sides.**
  Bluheim (route 531, session 37) played differently from Dolphin in all four turns, each
  time on a "random at most n%" rule. With the battle's seed matched (0x8053AA90), a log
  in the port's ship_ai_evaluate_rule and `oracle.py replay --trace-break 8014593C` (r3
  and rand's state just after the rule's rand call) put every roll on the one chain from
  that seed: turn 1's three rolls at calls 9,939 to 9,941 in the port and 9,945 to 9,947
  in Dolphin (one frame of six waiting calls later), each value the chain's at its call.
  From there turn 1's different play drew a different number of effect calls, so later
  deals sat 258 to 891 calls apart. Frame-sampled states (`--watch 803469A8:4`) only
  bracket the roll, since a frame draws 6 to 16 calls and Dolphin's sample can fall
  mid-frame; the breakpoint gives the call itself. The table is in
  [docs/game/ship-battles.md](game/ship-battles.md) (Against Dolphin, Bluheim).
- **When the same rolls give a different order, look for two draws in one expression.**
  Route 509 dealt the same four rolls at the same chain calls in the port and Dolphin, played
  the same cards for three turns, and still sat 434 calls apart by turn 4. Per-frame rand
  states and captures at the same port frames showed round 1's actions swapped (the party's
  Main Cannon first in the port, the enemy's torpedo first in Dolphin), each action drawing
  the same calls on both sides. The round's clash, ship_card_score_clash (0x80147CC8),
  compared `left + rand() % range >= right + rand() % range`: C leaves the operand order
  open, CodeWarrior drew the right (enemy) side's first and clang the left's, so each side
  got the other's number. With one statement per draw in retail's order the turn-4 offset
  is 16 calls, one menu frame of the replay. Read the retail asm for which result goes
  where (here `add r31, r31, r0` after the first `bl`); `tools/port/randorder.py check`
  now fails on any statement with two draws. Details:
  [docs/game/ship-battles.md](game/ship-battles.md) ("The clash's two draws").
- **When a replay's presses run out before a ship battle ends, mash A late and wait for the
  route.** Route 518's replay stopped synced: the port's last press closed the
  victory dialog, and Dolphin, a few frames behind, needed one more. The sync waited only
  240 frames for the next change, and that change was a fog word (0x80305BF8), which moves
  9 frames before the route does, so the battle-end rule (a 6,000-frame wait) never applied.
  `oracle.py replay --mash-late` now taps A once the pad has held still 30 frames while the
  next unmatched change is a route change or lies 30 frames before one, and gives such a
  wait the battle's 6,000 frames; a ship battle's end is its route change (from 500 to 531
  to any other route, while the main mode stays 6). 518 then synced to the end (shift
  +285).
- **A held stick at a prompt lands on the cursor's parity; release it on the Dolphin side
  only.** A dialog choice's cursor moves once, then every frame after 15 frames of holding,
  so a stick held a frame longer in Dolphin (it runs a few frames behind) can stop on the
  other answer, as on 524, where Dolphin's cursor stopped on the other choice from the
  port's; a Dolphin-only pad (`b524/pad_dolphin.txt`) with the stick zeroed over
  port frames 19,976 to 19,991 lands both on the same answer. 515 needed the same.
- **`--invincible-from` holds the party, not the enemy, so a battle can end a turn apart.**
  On 518 the rolls put the two sides' plays apart from turn 1, the party dealt other
  damage, and Dolphin's Valuan Gunboat sank after turn 3 (the results screen at port frame
  40,138) while the port's fought a fourth turn. Compare turns up to the shorter side's
  last, and read the route change before blaming a turn that one side never dealt.
- **Retrying a battle needs the save the session loaded, not a later card.** Blackbeard
  (route 500) was played in session 8, which loaded a world-map save that session 7 made
  at (-292.5, 25, 2,444.1) and sailed to Pirate Isle (frames 3,492 to 8,105). No kept card
  has that save: card-near-pirate-isle holds Shrine Island Landing, Walkway and Mid Ocean
  (the load list opens on #03, the newest, so Down goes to the empty #04), and none of them
  is the one session 8 loaded, so its replay cannot reach the battle. r500a.tec has no
  random rule and every branch gives the same play, so its moves are fixed anyway: rows 0,
  1, 3 and 4 are cannon unit 0 four times; row 2 is none, none, Focus, cannon unit 0.
- **Shift a route's presses by the encounter's offset before comparing a battle.**
  Route presses fall at absolute frames, and the random encounter started 3 frames
  apart (21386 in the port, 21383 in Dolphin), so each A press reached the battle 3
  frames earlier in the port: the intro countdown (fn_800304DC state 17) is cut short
  by A, and the port's battle ran 3 frames ahead. Subtract the offset from Dolphin's
  presses after the encounter, and the streams then match frame for frame.
- **Resuming Dolphin from a saved state drops the press held across it.** The drivers
  release the pad before `load_state`, so a `hold_gc_buttons` that spanned the saved
  frame is lost: from `d21000.sav` (UP held to 21002) Vyse walked past the random
  encounter. Re-hold the remaining frames of any press that covers the loaded frame.
- **Trace the fog before suspecting a screen effect for a haze.** Session 28's stick
  close-up on the Deserted Island (frames 118,550 to 121,440) looked washed out, as if
  a filter lay over it. The close-up runs the real-shadow passes (fn_802AB608,
  fn_802ABB9C, which copy the frame's red channel), but switching off their last
  multiply left the haze unchanged. A trace of GXSetFog (fn_802517A8) showed the cause:
  an event script command (fn_80200FC4 or fn_80201228) sets the fog record
  lbl_80305BE8 to colour 200,225,255, start 0.2, end 0.6 and width −600, and
  fn_800D2140 turns that into an exponential fog from −633 to 8,897. A negative start
  gives even the nearest pixels about 31% fog colour (1 − 2^(−8 × 633/9,530)). The
  island's normal fog (start 25.8) leaves near things clear. The values are authored
  and pass through decomp code unchanged, and Dolphin's record for the island's normal
  fog matched the port's byte for byte, so the haze was taken as retail. Dolphin
  couldn't show the scene itself (next item).
- **A session replay in Dolphin can't follow progress that needed random battles.** The
  replay holds encounters off (`--or 80310BBC:2`), so it never gets the drops a story
  step needs (session 28 turned battles on to get them). Even with battles on, Dolphin's
  battles would differ from the session's. To see a later scene in Dolphin, start from
  a save made near it. A replay also hung twice, idle at frame 1,706: a pause request
  that landed after the resume left Dolphin paused, and `wait_frames` waited out its
  one-hour timeout. The replay now waits in 5-second slices and resumes a paused
  Dolphin. `--watch ADDRESS:SIZE` logs retail bytes with the frame whenever they change.
  Since then, `--no-encounters` / `--cheat-menu` run the port's cheats menu over the
  recording (`cheat_menu` in oracle.py), so Dolphin gets the session's toggles (session
  28: battles on foot back on at frame 95,592) and the menu's input stays hidden from
  the game. play.sh also records the session's seeds (`seedsN.txt`) for `--seeds`.
- **Lining a replay up at loads doesn't make Dolphin follow a walk.** Session 28 loads
  its save and reaches the island at frame 1,690 in the port and 1,698 in Dolphin, and
  from then on every press lands 8 frames off. `oracle.py replay --sync PORT_LOG` moves
  the presses at each change of the words a port run watched (`ADDRESS ?` in a --cheat
  file: the mode lbl_803475CC, the route lbl_80311AC4 and the fog layer lbl_80305BE8).
  With it, every load in the first 5,000 frames matched within 1 to 5 frames. Vyse
  still walked elsewhere: his first step after the load (port frame 1,747, Dolphin
  1,753) was already 0.1 to 0.3 units off, and by frame 2,000 he was 40 units away. The
  game runs a frame's logic during loads (main's wait loop steps the loader,
  fn_801DC420) and Dolphin charges the game's CPU time while `--fast` doesn't (decision
  0015), so loads end after a different number of game frames, and no single shift
  makes the two states equal. Two traps on the way: the port logs a watched word as the
  host reads it, so a byte record (the fog layer) reads byte-swapped against Dolphin's;
  and holding presses for a change Dolphin never makes ate 600 frames of input. Watching
  `[80347450]+38` (Vyse's position) in both is what showed the split.
  Steering Dolphin's Vyse with the stick toward the port's path (`replay --follow`)
  didn't hold either: the stick moves him relative to a camera that turns, a learned
  stick-to-world angle went stale within a few frames, and near the lifeboat (port frame
  1,953) he walked away from the path, then pressed A at the wrong thing. What works is
  putting him where the port's Vyse stood after the previous frame (the --trace-pos
  file's position, and its heading at +0x4A) whenever he is more than 0.3 units off;
  through frame 9,000 that took 519 placements and he stayed within 0.4 units.
- **Dolphin's memory card takes frames the port's doesn't, so sync on the card-work
  flag.** At session 28's save point (port frame 6,639) the port's save menu scans the
  card in one frame, while Dolphin showed "Collecting file information" for about 17
  frames and saving took 28 more. The recording's presses ran ahead: the port was back
  in the field at frame 6,800 while Dolphin sat in the slot menu, and later presses
  wandered off (517 units off by frame 9,000). Holding the port's time while the SDK's
  card block (lbl_80318360 +4) read busy caught only 72 of those frames, because the scan
  waits between card calls too. The game's own flag lbl_803475D0 is 1 for the whole card
  job (fn_801A2D60 sets it; the save menu's fn_8019EFF8 and fn_8019F44C clear it), so watching it with the other sync
  words (tools/oracle/sync_watches.txt) holds the presses until Dolphin's card is done;
  frame 8,000's capture then matched the port (mean difference 1.3, from 80.8).
- **A word that fades is not a load marker; sync only on changes near where the
  replay is.** Following session 30 in Dolphin (`replay --follow`, 2026-11-09, to get a
  reference for the Daccat's Island battle fire) kept losing the sync on the fog colour
  (lbl_80305BF8). Through a transition it steps every frame or two and rounds a step
  apart in Dolphin, and the world map's colour keeps coming back to the same values,
  so a change could match one minutes away. Sync now drops a word's changes when four
  or more fall within 60 frames (keeping the first), matches only changes within 300
  port frames of the replay, and lets each byte differ by 2. It still drifted to a
  shift of -118 frames at about port frame 28,000: Daccat's fog changes slowly and
  with noise, so the fade filter misses it. Following through Daccat needs the fog left
  out of the sync words there, or another way to bring Dolphin to the scene; parked.
- **Find a field object's difference by dumping every actor in both.** fn_800A0028
  (actor pose update) takes each actor payload in r3/x0 once a frame; dump 0x270 bytes
  per call in both, match by the id at +0x17A and skip the guest addresses. The cabin
  chest's four actors (0x100E..0x1011) had motion frame 18 and speed 1.0 (+0x18C, +0x190)
  in the port and 0 and 0 in Dolphin; a Dolphin write memcheck on +0x190 named the
  writer, fn_8019DF70's start state, which the decomp's 8-byte pointers made store at
  +0x194. Actor heap addresses differ between port runs, so find the actor by id at run
  time before setting an lldb watchpoint.
- **Run the port unattended through `tools/run/run.py`.** Port runs started from ad-hoc
  scripts outlived them (five windows in the Dock, one an ASan run suspended for 11
  hours); run.py starts `--background` runs, kills them on exit, signal or `--timeout`,
  and fails on a FATAL or ASan report:
  [docs/lessons/stuck-dolphin-processes.md](lessons/stuck-dolphin-processes.md).
- **Start and stop the oracle Dolphin with `oracle.py launch` and `oracle.py stop`.** A
  private `-u` user dir turns the stop confirmation back on, so a plain `kill` left
  Dolphins waiting on "Do you want to stop the current emulation?"; a dozen pushed the
  load average past 100:
  [docs/lessons/stuck-dolphin-processes.md](lessons/stuck-dolphin-processes.md).
- **Under host load, keep each automation call short and checkpoint often.** With the
  load average near 100, `advance_frames` of a few hundred frames failed with "timed out
  waiting for pause", and the Dolphin then sat at 0% CPU or exited; a frame-dumping
  Dolphin also stopped writing dumps without an error, so check the newest dump's time.
  Advance at most 10 frames per call, save a state every few hundred frames, and resume
  from it. Also, `pgrep -f name.py` in a wait loop matches the waiting shell itself.
- **Play a hand-recorded session in Dolphin with `oracle.py replay`, not stick
  overrides.** Endymion played from Pirate Isle's arrival to Dyne's office by keyboard,
  recorded with `--record-pad` (658 changes over 14,105 frames, sticks at 0 or ±127,
  diagonals included). Dolphin's `set_gc_pad_state` feeds its sticks through the
  emulated controller's gate and calibration, so a diagonal of 1.0, 1.0 doesn't reach
  the game as 127, 127. The dolphin-ai fork's `set_gc_pad_script` method takes the
  recording's raw values per presented frame and writes them into the controller's
  status after its input mapping (`SI_DeviceGCController::GetPadStatus`), so the game
  reads what the port read. With it, Dolphin walked the same path through the hideout
  and reached Dyne's scene on the same frame; 55 captures 250 frames apart differed only
  by animation phase (mean pixel difference 0 to 18, the high ones on camera pans).
  Load the whole script right after `launch`, before the recording's first change.
- **Steer by the player's facing, and expect the game to move the player too.** The
  autopilot (docs/autopilot.md) first learned the camera's turn from the player's
  movement over six frames. It zigzagged, because the position lags the stick while the
  camera keeps turning. The facing (actor +0x48) answers the stick at once, so learning
  from it walked straight. Learning also gave the sign: the stick's frame is mirrored
  against the ground's x and z. Two traps followed, from treating the session's trace as
  the player's own steps:
  - At the hideout's shop door, the game walks the player in and back out after A.
    Endymion happened to push the stick during the walk-out, so the trace looked like his
    walk. The autopilot then tried to walk it as well and got stuck.
  - At the ladder, A works only while walking into it, and the climb is a held stick at
    one x, z. A stop-and-press missed it, and a stand-still `wait` never climbed.
  Replaying the session's own input wherever the player stood still, and pressing while
  walking where the session did, took it through.
- **Don't overwrite a session's recording when the session crashes.** Endymion's
  session crashed beside Shrine Island, and relaunching with the same command truncated
  `pad4.txt` and `pos4.txt` before anyone had read them. The crash report
  (~/Library/Logs/DiagnosticReports/skies-eternal-*.ips) still gave the stack, and his
  last save on the card reproduced it: load, then press A beside the island. The port
  now renames a non-empty `--record-pad` or `--trace-pos` file to `NAME.1`, `.2`, ...
  before writing a new one.
- **A unit family that never ran on the host can hide behind one fault.** Arriving at
  Shrine Island builds a vertex set (fn_801DF988) for an actor's model: a copy of its
  vertices that a wave and a projection effect move. fn_801DF600 faulted in
  fn_801CB1AC on `0x918a439c918a4818`, the model's first two words read as one 8-byte
  pointer. The layout transform had converted the Ninja objects' slots but not the
  model's vertex list. Beyond that one read, the whole family was host-shaped over a
  retail-shaped block:
  - fn_801DF988's header grew to 0x58 bytes, so its records at +0x50 overwrote the
    records slot;
  - fn_801DF500 wrote 24-byte records at a 0xC stride;
  - the readers took the chunk headers as big-endian halfwords from host-order words;
  - fn_801E0CB8 passed the header's 32-bit slots to a walk that takes pointers.
  Twelve overrides keep the set in retail layout with guest addresses
  (`src/game/include/vertex_set.h`). After them, the arrival matches Dolphin from the same
  save.
- **Open every screen a new scene offers before calling it done.** After the Shrine
  Island fix, opening the Map from the island's menu crashed in fn_801D843C: a sprite
  group (retail layout, sprite.h) read through a host-pointer view, its texture records
  and entries words taken as one 8-byte pointer (`0x43e0000000000006`). Three more
  plain-decomp sprite-group units shared the view (fn_801D616C, fn_801D7ED4,
  fn_801D81C0); they had passed every route because nothing drew them. With them
  fixed the map drew two brown triangles that Dolphin doesn't. Skipping draw calls
  one at a time (an environment-variable early return in each suspect, removed after)
  ruled out the overridden drawers and pointed at the island label's pointer triangle
  (fn_800EF734 → fn_801D78EC): its 0x30-byte record has a 32-bit enabled word at
  +0x08 that the decomp declared a pointer, so the colour and all eight coordinates
  were read 4 bytes late. Retail draws the triangle at alpha 0 until a label fades in.
- **Random battles need the port's seeds and its timing to replay in Dolphin.** The
  same inputs from the same card sent Dolphin and the port down different paths at the
  first world-map encounter: the game reseeds from `OSGetTick` at each scene load and
  battle (srand, fn_8025ECBC), and the two clocks differ (seed `28ca6f66` against
  `5869b958` at frame 370). `--trace-seeds` writes the port's reseeds and
  `oracle.py replay --seeds` gives them to Dolphin's srand in order (a breakpoint on its
  entry, a step over the store, a write). Even then Dolphin reseeded 3 frames earlier
  (367 against 370) and hit its next scene load where the port met a battle, so a
  frame-locked pad script drifts once loads differ. Compare a battle by starting both
  at it, not by replaying the walk that found it.
- **To compare one spot deep in a session, put the player there in both, then drive
  Dolphin by hand.** Endymion saw torch flames hanging off their braziers on a jungle
  ladder in Horteka (session 22, frame 50,000) and asked whether Dolphin drew them the
  same. Replaying the session in Dolphin failed twice: its first ship battle (frame
  1,947) was played with `--easy-battles`, so Dolphin's crew ran out of spirit and the
  battle never ended (now `oracle.py replay --easy-ships`); with that, Dolphin still
  drifted on the world map by frame 10,000, a few frames off at a discovery popup. A
  walk from a save in the same area didn't hold either: the port walked to the ladder by
  `--autopilot` (`goto` from session 22's own waypoints, then `face 49152` and
  `press A 20 walk` to mount it), but its recorded pad, replayed in Dolphin from the same
  card, wandered off after 2.5 units of difference at frame 1,000, even with Vyse's
  position (actor `lbl_80347450` + 0x38) written to the port's at frame 991. What
  worked: write the position at the ladder's top (-268, 16, 56), let Dolphin's camera
  settle, and send a short pad file through `oracle.py replay` (stick right with A to
  mount, down to descend), then climb to the port's height (y -104.1, read back from
  memory) and capture once the camera stops. The two frames then lined up nearly pixel
  for pixel, and the flames sat off their braziers the same way in both: that's how the
  game draws them. The stick moves the player relative to the camera, so the recorded
  stick from the port pointed somewhere else once Dolphin's camera faced another way.
- **A soak test finds what a route doesn't.** `--autopilot` with `sail 40000` from
  beside Shrine Island fought five random battles unattended: one crash in the battle
  menu (fn_80025518 read a sprite group's entries word as an 8-byte pointer), then
  results screens and level-ups as retail. The fifth, against a Pyri group, ended in a
  game over, and the soft reset that follows stopped the port (fn_801DC62C trapped on
  a second boot).
- **A soft reset is main calling boot again, not OSResetSystem.** After a game over,
  main's session loop ends and calls fn_801DC62C a second time. Retail then clears the
  static band (fn_801DBBF0: 0x80302A00..0x8031693C and two smaller ranges), keeping the
  resource cache's 0x204-byte directory at 0x80800000 (fn_8022A824, fn_8022A7F4), and
  boots again. The port keeps state the clear can't reach (host layouts of retail data,
  aurora, the converters' registries), so it restarts the process with its arguments
  instead (`skies_restart`, `src/host/log.c`), less the options tied to the first
  session's frames (`--press`, `--replay-pad`, `--autopilot`, `--capture`). The Pyri
  game over from Endymion's Shrine Island save now returns to the boot logos and the
  title, and the new session ran 20,000 frames.
- **Count what has run, then audit what hasn't.** Three crash families in one day
  (Shrine Island's vertex set, the Map screen's sprite groups, the battle menu's icon)
  had passed every route because nothing had called them. A coverage build
  (`-DSKIES_FUNCTION_COVERAGE=ON`, `--trace-coverage`; docs/coverage.md) showed that
  Endymion's sessions and the opening reach 49% of the game units. Reading the 483
  never-run units with pointer views against their callers found about 85 more of the
  same bug, which were fixed before any scene reached them; the routes replay with the
  same RNG and positions after the fixes. Rerun the count after each new area.
- **Stress a boss with `--invincible` and Guard.** From Endymion's recording up to the
  Shrine Island boss (`--invincible-from 30000`, then autopilot `roam 30000 guard`), the
  party guards every turn and Sentinel works through Blaster, Target Search, its attack
  and counters for minutes on end; the fight, the results and the scenes after it ran
  without a crash. The command ring opens on Attack and Guard is one step left of it.
- **Check `config/units.json` for trap units before a new area, not only the coverage
  count.** The coverage audit lists functions that never ran, but a trap unit has no
  code to run: the build links a stub that stops the game with "the game called
  fn_X, which the port does not provide yet". On 2026-10-09 the first shop's Buy list
  stopped on fn_801B28D4 (the stat comparison page), and Sell on fn_801B11EC (the item
  detail panel). Both were traps because their decomp units include
  `generated/menu_rodata.h`, a header made from the retail image, for their share of
  the menu pool lbl_802B6A18. Six units were trapped that way (the shop's four, a
  rumble combination and the ship-battle command decoder). Each became an override
  that reads the pool in the retail image at the unit's own offsets: the item lists'
  words as guest addresses, the stat positions (+0x2434) only after curating
  lbl_802B8E20 as words, since no unit had declared them and they had stayed big-endian.
  Porting fn_80154CC4 also showed that fn_8015519C took its caller's stack buffers as
  s32. `grep '"trap"' config/units.json` lists what is left.
- **Settle against a wall before a closed-loop step when the route will be replayed
  in Dolphin.** The autopilot's `walkto` in Erinn's shop was steered by the port's
  positions, and its recording sent Dolphin's Vyse past the counter: the shop's
  scene load ended a few frames apart in the two, so every later stick input landed
  on another position. Waiting 150 frames after the door, then held sticks (right 20
  frames, down 90 into the counter, up 12 to face it) and A while walking, put both at
  the counter. Buy and Sell then matched Dolphin to a mean pixel difference of 1.3 to
  2.8 over 14 captures (build/shop routes, 2026-10-09).
- **Put the start card back in Dolphin's GCI folder before every replay.** The game
  saves into it during the run. A second replay of the same recording loaded the save
  Endymion had made halfway through: at frame 1000 Dolphin showed the Pirate's Grave
  card where the port's frame was black (mean difference 76.7). Copying the start
  card's `.gci` files back in made the next run match again.
- **Rebuild the Dolphin fork in a fresh build directory after an Xcode change.** With
  Xcode.app removed, `build-app` failed to link (its cache names that SDK's
  `libbz2.tbd`). Re-pointing the cache then hit Homebrew's moved mbedtls headers and
  libc++ header-order errors. A new build directory configured under Xcode-beta with
  `-DUSE_SYSTEM_MBEDTLS=OFF -DENABLE_VULKAN=OFF` built in a few minutes. MoltenVK's
  project asks for macOS 10.15, below the beta SDK's minimum of 12; Dolphin draws with
  Metal on the Mac anyway.
- **The port's `--capture` saves the window's pixels: 2560x1920 on a Retina Mac, about
  15 MB a frame.** A capture every 10 frames filled 8 GB in 600 frames. Downscale and
  delete each capture as it lands.
- **Normalise the position against a wall before a precise move on a route.** On the
  ship's outside balcony the same closed-loop steps that put Dolphin on the ladder sent
  the port to another spot, because the two gave control a few frames apart. Waiting,
  holding into the balcony's corner, then a fixed sequence (RIGHT 4, UP 3, A) climbs
  onto the ladder in both. With the port's seeds written in Dolphin, the random
  encounter on Alfonso's ship started on the same frame (21386 against 21383), but the
  battle's turns then differed, so match battles by their start, not their length.
- **Trace disc reads in both to time loads.** DVDReadAsyncPrio (0x8023AB88; r5 length,
  r6 offset) and its completion cbForReadAsync (0x8023AC48) in Dolphin, `fn_8023AB88`
  and `deliver_read` in the port. Dolphin models the drive's 1 MiB read-ahead buffer
  (DVDInterface::ScheduleReads, 32 MiB/s from the buffer). A game that streams a file
  in sequential 128 KiB reads gets each one in about 1 field there, against 2.5 in the
  port, so the opening scene started 9 frames later in the port. The port models the
  buffer now (decision 0015); count fields per chunk with both traces over frames
  1000 to 2300.
  - A battle's load timing moves its random chain, and with it the enemy's moves.
    Session 41's Chameleon (route 540, 2026-11-19) streams a 1.25 MiB file (disc
    0x3EAC8438) in ten 128 KiB reads as the battle opens. Dolphin asked for each one the
    frame after the last (port frames 72,100 to 72,108); the port took 1 or 2 frames per
    chunk (72,099 to 72,111), and read the next file at 72,115 against 72,113. The
    ships' gun tasks (`ship_two_cannon_attack_task`, `ship_gun_turret_task`) draw from
    the chain every game loop once they exist, 14 draws a loop for the two ships, while
    `ship_route_reset_callback` keeps raising the flag at +0x9F0 of the ship's record
    that `ship_shp_task` counts down. Dolphin's guns started 2 loops earlier, so its chain
    stood 28 draws ahead from then on: at the first enemy decision (73,446) its AI drew
    0x5320 where the port's drew 0x4757, and chose Focus and cannon u1 instead of cannon
    u2 and cannon u0. With the port's chain written through that frame
    (`--follow-rng-until 73448`), Dolphin chose the port's plays exactly. The Raja (537)
    did the same. Found with `replay --follow-rng-log`, which writes Dolphin's chain at
    each followed frame (index both along the chain from the battle's seed and subtract),
    then `--trace-dvd` on both. A trap on the way: Dolphin's frame counter ticks partway
    through the game loop (after the enemy's guns here), so a per-frame trace makes the
    task order look different from the port's (it isn't), and a decision frame's draws
    look like 14 + 11 against 7. Compare whole loops, not frame numbers. Not fixed: in the
    port half the chunks complete in the frame after their request and are asked for
    again a frame later, the turnaround under `--fast` of
    [boss-intro-load-lag.md](lessons/boss-intro-load-lag.md) on top of decision 0015's
    drive model.
- **Aurora's file infos all start at disc offset 0.** DVDFastOpen sets `startAddr` to
  0, so a drive model fed `startAddr + offset` saw every file at the disc's first byte:
  two files read in turn looked like one, the head never seeked between files, and
  every read streamed at the inner edge's rate. `src/sdk/dvd.c` takes each file's
  offset from the disc's fst.bin instead. Under `--fast`, also check what the game
  polls while a read is in flight: the loader pump polls the retrace count, and a poll
  that jumped straight to the field boundary made a 4 ms buffered read cost a frame.
- **Aurora stretches a texture copy over its destination; the console does not.** The
  battle-intro swirl (port 8853) showed a magnified top-left corner of the frame, the
  deck floor, instead of Vyse and Aika; copying one to one took the mean pixel
  difference from 21-26 to 2-3:
  [docs/lessons/aurora-texture-copy.md](lessons/aurora-texture-copy.md).
- **A killed automation client leaves Dolphin refusing connections.** Stopping a driver
  in the middle of a call (`pkill` on the script) left the socket refusing every new
  client; only `oracle.py launch` again got it back. Also, `pkill -f` on a pattern the
  command line doesn't contain (a relative `drive.py`) kills nothing, and the driver's
  own restart logic then launches more Dolphins on the same socket. Dolphin also
  rewrites the user dir's Config/*.ini on exit, so stop it before editing Logger.ini.
- **Clear Dolphin's frame dumps when a driver loads a state.** The dump counter
  restarts with each launch, so one leftover `framedump_6875.png` from an earlier
  instance outnumbered every new dump and the driver kept none.
- **A random encounter freezes the player where the presses left him, a frame apart.**
  With every seed matched, the port moved one frame earlier than Dolphin on the same
  presses and its encounter on Alfonso's ship froze Vyse 3 frames later, so after the
  battle he stood 2.4 units away (2.9, 198.9 against 5.2, 198.5) and the route's walk
  missed the trigger of Alfonso's taunt in Dolphin; it walked into the next room
  instead. Trace both positions per frame (actor at `*lbl_80347450`, +0x38) to find
  where paths split. A one-time write of the port's position and heading (actor
  +0x38..+0x4B) into Dolphin while Vyse idles (23600) put both on the route to Antonio.
- **Read a file into a variable before writing it back, and never truncate it.** A shell
  redirect to the file a command is still reading (`tool file > file`) empties it before
  the command runs, and a script that opens a file for writing before reading it loses
  it. Edits to this file are made as `text = open(p).read()`, change, check the length
  grew as expected, write back, diff.
- **Kill your own processes by PID, never by a pattern another run can match.** A run.py
  capture to frame 40000 ended after 1.5 minutes with exit 0, no FATAL and no captures
  (the log stopped at a musyx bank load, then "Device lost"). Cause: an lldb seed-trace
  helper ended with `pkill -f "skies-eternal --disc.*--frames 40000 "`, which also matched
  the capture run's command line; aurora's SIGTERM teardown looks like a normal end.
  Found by the timing: the lldb run had finished at the same minute. Let lldb end its own
  process (`-k kill`) or kill the PID you started.
- **Dolphin's frame counter jumps by one on `load_state`.** A state saved at frame N
  resumes as N + 1 (d28400 -> 28401, r1_bridge 33985 -> 33986). Presses recorded by hand
  across a second load were one frame late against a continuous replay. Replay a recorded
  route from one state in one run, shifting presses after each later load by -1, and
  compare positions per frame with the port before trusting it.
- **Steer a route by the camera yaw, not by trial.** In the Little Jack's hold a greedy
  walk that probed the eight stick directions oscillated as the camera turned (40 steps
  without reaching a point 10 units away). Field movement is camera-relative: stick
  direction s (UP 0, RIGHT 0x4000, ...) walks at heading yaw + 0x8000 - s, where yaw is
  the s32 at lbl_80311970 +0x20 and heading = atan2(dx, dz) in 16-bit units (actor
  +0x48; UP gave heading 0x9EE9 at yaw 0x1EEB). Steering by that formula reached the
  ladder in three waypoints, and the recorded presses replay in the port.
- **Under `--fast` a disc read's completion reaches the loader a frame late.** The
  Antonio intro's copies start at 28598 in the port against 28595 in Dolphin, with
  every read's latency equal within a frame; the loader asks for the next read 1-2
  frames after a completion (28515 -> 28517) where Dolphin asks in the same frame,
  because `--fast` gives the game's frame work no time. Compare turnaround, not only
  latency: [docs/lessons/boss-intro-load-lag.md](lessons/boss-intro-load-lag.md).
  Milestone 3 found that letting a frame see reads that end within its work changes
  nothing there; the cause is frame pacing (AKLZ decoding stretches Dolphin's frames
  to three fields), which needs a CPU cost model (same case).
- **Skip early hits natively: `breakpoint modify -i N`.** A position trace with a Python
  callback on fn_8023E460 (once per frame) reached frame 26000 after 13 minutes, about
  30 ms a hit, and a callback on every heap free under ASan produced nothing in 75
  minutes. An ignore count on a frame breakpoint whose command then enables the real
  breakpoints lands on frame 34980 in about 10 minutes; for frees under ASan, a
  temporary print in the code is faster still.

- **A run that dies without a log line left a crash report; read it before reaching for
  lldb.** The first save-menu test (opening-second-battle to 14995, then `lbl_803473B4`
  set by `--cheat`) ended with exit -11 and no FATAL. macOS had written
  `~/Library/Logs/DiagnosticReports/skies-eternal-<time>.ips`; its JSON body's triggered
  thread gave `fn_801A18FC + 20 (fn_801A18FC.c:19)` under `fn_8022642C`, the card menu's
  state 0 reading its payload at the task's retail +0x24. A trap (`skies_trap` under
  `fn_80252E4C`, the SDK's TEXGet, which nothing provided) showed the same way as SIGABRT.
- **A greyed-out choice that ignores the pad is the game's decision, not a lost press.**
  On the title screen DOWN never moved the cursor to Continue, at 1360, 1400 or 1460,
  held 4 or 6 frames, with an empty card and then with a valid save. fn_801D91F4 skips a
  disabled entry, and Continue is enabled only when fn_801A3510 finds a save
  (fn_801A37D8 -> fn_801A388C), which compared the directory entry's "GEAE" and "8P" as
  a big-endian word and halfword (0x47454145, 0x3850; the host reads 0x45414547,
  0x5038), so it never matched. With the characters compared, Continue comes up
  preselected. Read the menu's input handler for an enable flag before retiming presses.
- **Where the player stands after a load is the scene script's choice, and a spot is
  more than a pose.** A save on Alfonso's lower balcony loads in the ship's red save room,
  in Dolphin as in the port: the load branch of the scene script (variable 15 = 20000)
  places him at its save point. Writing the saved pose afterwards left him on the save
  room's ground (probe record +0x2A, which picks the light area) with the camera, colour,
  lights and ship map the scripts set on the way to the room; on the balcony those come
  from trigger entries along the path. `--load-where-saved` moves the ground with the pose
  and records the rest in the save (decisions 0017 and 0033):
  [docs/lessons/save-load-placement.md](lessons/save-load-placement.md).

- **Ask Dolphin what retail does before fixing what looks wrong.** On the title screen
  (PR #12), comparing frames, texture dumps and breakpoint values with Dolphin found two
  root causes in under an hour: all 130 textures decoded identically, which ruled out
  the texture path at once, and retail's fog colour, read at a breakpoint, ruled out fog
  for the red sky (it was the fade colours' swap, below), which saved a wrong fix.
- **Ask the game's collision the way the player does: from the mesh it stands on, and
  keep the level.** Pathfinding on Pirate Isle (2026-10-09) went wrong three times before
  `walkto` crossed the island. The map stopped at a bridge, because the floor query asked
  about every mesh answers with the first that has a floor (the ground 55 units below);
  the player's query starts from its own mesh and that mesh's neighbours. Then the map was
  a single point, because the actor's +0x1B8 is a pointer to the collision state, not the
  state. Then the walk stuck under a boardwalk: the shortened path drew a straight from
  the boardwalk (height 48) to a road point below it (height 3), which passed the test
  because the end height was never compared. Full case:
  [docs/lessons/pathfinding-collision.md](lessons/pathfinding-collision.md).
- **Capture frames with the port's `--capture`, not a screen grab.** Screen capture took
  the whole desktop.
- **Script the pad for unattended runs: `--press FRAME:BUTTONS[:HOLD]`.** It let boot
  runs pass the title and start New Game with nobody at the controller.
- **ASan plus `--frames N` is the boot loop.** Fix the first trap or ASan report, rerun,
  repeat. `SKIES_HEAP_CHECK=1` checks every heap after each allocation.
- **To win a fight on both sides with the seeds matched, write the same stat once in
  each.** Antonio (PR #45) is battle member 4 in Dolphin (`[0x80309DF4]`), whose record
  names アントニオ, with HP at +0x14 reading 565 of 565; one write of 0x14 there at 28,500 on
  both sides. With that, a scene-by-scene comparison from the random battle (22,940) to
  the crystal vision (30,950) matched within 1-2 frames, and the boss intro's four RNG
  calls between 28,429 and 28,780 matched in state and caller, with no cheat before the
  write.
- **Dolphin's JIT keeps running a function you patched over; save and reload a state
  after `write_memory`.** Writing `blr` over fn_800DC828 (fldAsterWall) through the
  automation socket left the frame unchanged, which read as "the wall is drawn
  elsewhere". A breakpoint on the instruction after the `blr` still hit: the JIT
  block compiled before the write kept running. After `save_state` and `load_state`
  of the patched memory the breakpoint stopped hitting. Check a patch with a
  breakpoint past it before trusting an A/B. The real answer, from killing the six
  tasks (state 0xFF at +0x19): the world map's cloud wall is not those actors.
- **To find what draws a stray shape, switch each replacement off in turn, and don't
  stop at the first one that removes it if the others depend on it.** In the boot intro
  with the Eternal logo (2026-11-14), frames 1094–1110 showed a big dark-blue blob in
  the shape of a logo behind the flash; the original shows a pale cyan burst there.
  The 2D trace (`--trace-2d`) listed one orthographic draw in that window, our flash
  quad, and the blob was its size. But changing the flash mask left the blob as it
  was, and the trace never lists a 3D draw. A temporary `SKIES_INTRO_SKIP=<kind>`
  switch in `src/features/logo/intro_logo.cpp` left the blob with the banner, flat logo,
  flash, trails or white flashes switched off. Switching off the letters removed it,
  but only because without a letter nothing else is laid out or replaced at all. A log
  of every model drawn at frame 1096 found the cause: an unreplaced model,
  `ei090111`, with extent x −199..191, z −146.7..−81.8. It is a lofted trail of the
  whole Legends logo outline, and the right end of its banner made the curve that
  looked like our wing. It drew with its own material. The blue shape was its additive
  trail over the scene; the shape only looked like ours. Replacing it with a loft of
  the Eternal outline fixed it. The same session's red, blue and black test tints of
  the trail texture also settled the trails' blend: red stayed red, and blue and black
  vanished against the sky, so it is additive. (The yellow-green they showed was our
  own bug; see the next item.)
- **Read a material colour's byte order from the function that unpacks it, and measure
  a tint per channel instead of reasoning from a white test.** The Eternal intro's
  light trails came out yellow-green, worst over the dark cloud floor (2026-11-14).
  The first diagnosis, "the game's trail material tints yellow-green", was never
  measured, and a dim grey texture was tuned to hide it. The fix came from three
  measurements. First, a temporary `SKIES_INTRO_TRAIL_RGB=r,g,b` switch set the trail
  textures to pure red, green and blue, 60 each; diffing captures against all-black
  trails (same `--fast` frames) gave the added light per channel: red ×0.46, green
  ×1.2, blue ×0.06, each channel independent. Second, a log of the scene globals at
  each trail draw showed `lbl_80347EEC` = 0x820 and `lbl_80345818` = (fade, −0.61, 0,
  0): `fn_8029D698` adds that offset to the diffuse, so the game itself cuts the red
  (its Legends trail art is meant to read cyan). Zeroing the colour part fixed red but
  not blue. Third, a temporary GX state dump in aurora, at the draw call right after
  the trail model was loaded (not after the model: by then the state is another
  draw's), showed the trail's channel material colour as (0.99, 0.99, 0.05). The
  0.05 was ours: `build_lists` in `src/features/logo/intro_logo.cpp` shared a trail's alpha
  across its 24 slices by scaling the high byte of the diffuse's first halfword,
  taking it for alpha. `fn_8029D698` unpacks that halfword as B<<8|G and the second
  as R<<8|A, so the scaling set blue to 1.2/24 of 255 and never touched alpha. The fix
  dropped that scaling, keeps the scene offset's alpha but not its colour while our
  trails draw, and tints the strokes pale sapphire (28, 33, 42).
- **Art cut from one picture to be put back together must also be looked at alone, the way
  it moves.** The intro's letter cards (`pieces.png`) are the Eternal logo cut along the
  gaps between its glyphs, each piece running on past its cut under its neighbours, so
  the landed letters make the logo exactly. But ARCADIA's glyphs sit on one shared blue
  backing and touch each other, so every cut runs through blue and white strokes, and a
  card flying in alone showed its cut as a torn edge, with scraps of the next letter's
  rims and halo: in the 60 fps landing clip (Endymion, 2026-12-07) the letters looked
  torn as they tumbled in, ticks 1023 to 1056, in the tick pictures as much as the
  in-betweens, so not an `--fps` pairing fault. Dolphin and `--legacy-title-logo` showed
  retail's glyphs flying in clean, ghost copies and all. Laying the ARCADIA cells side by
  side over a flat sky (a few lines of PIL) showed the tear at once, without a game run.
  The fix keeps `pieces.png` for landed letters and adds a flight art (`flight.png`, its
  alpha only): each piece alone, fading out inside its cuts. A letter flies with it and
  shows its piece from 0.9 units short of rest, where it already lines up with its
  neighbours: switching at rest left its seams as gaps for a frame. A trace of the letter
  matrices (relative to the glyph S's, which every landed letter shares) gave the last
  steps, 13.7, 5.7, 0.9 and 0, and the draw order, last letter first and the S last. Two
  traps on the way: `--capture`'s frame number is `skies_vi_frames()` less one, and a
  1920x1080 window on this Mac's display came out 3456x1938, so crops taken at fixed
  coordinates showed only sky (see the `--window-size` item above).

- **An option that changes how the game plays breaks every recorded session at its first
  use, so test it from the frame under test (`SKIES_QUICK_FROM`), not from boot.** The
  first `--quick-diving` test replayed session 36's pad (`--replay-pad pad36.txt`) with
  the option on from frame 0, meaning to compare the autopilot's walk across a flooded
  hall from frame 8380. The suit first goes on at frame 1945; with the option, Vyse
  crossed that hall faster than Endymion had, so the replayed presses landed elsewhere:
  the suit came off at 2292 instead of 2406, and by 8480 he stood at x 247.9 instead of
  where the autopilot's first waypoints were, which it then skipped and gave up on
  ("line 2 stuck at 247.9 1285.3"). The fix was `SKIES_QUICK_FROM=<frame>`
  (src/features/quickmove): the quick options take effect only from that presented
  frame, so the session replays as played up to the stretch under test. With 8300 (the
  suit goes on at 8329), both runs reached the hall's end on the same path, 1,289 walking
  frames against 2,514. The same went for the second ladder of the opening route: with
  `--quick-ladders` from boot the route desynced after Alfonso's ship's ladder, and from
  33400 it reached the Little Jack's ladder in step.
- **Read a dispatch table from the disc before trusting the names of the functions in
  it.** The player's action-state handlers are a table in the DOL (`lbl_802E4F50`, 26
  entries), retail data the port reads at run time, so the handlers were named from
  their code alone, before anyone read the table: state 5 became
  `player_ship_dock_at_stop` and state 6 `player_ship_take_off`, because they walk an
  actor onto a "stop" volume and play a motion picked by its kind. Reading the table
  from `main.dol` (and `--trace-action`, which logs the state at +0x170) showed they are
  getting on and getting off a ladder: state 5 at frame 24855 of the opening as Vyse
  steps onto Alfonso's ship's ladder, state 6 at 25199 as he steps off. The handlers of
  14 (`player_ship_turn_onto_dock`, getting off a rope) were misnamed the same way.
  docs/game/moving-around.md has the table; the doc comments now say what they do.
- **A script's every branch is not the path the player takes: classify an entry by what it
  can do, then act on what it does.** The first `--quick-doors` sped an entry up only if
  no instruction reachable from it could show a message, to keep conversations at the
  console's speed. On the opening route (paced from frame 14000) it sped up nothing: the
  cabin doors of Alfonso's ship (me101b's M04100 and M04101, opened at 15170 and 15410)
  swing with `post_type6_tag14`, but each has a second branch, taken while flag 0x9FC is
  set, that says "Damn… The door's locked." The classifier had marked them
  "not a door" when the script loaded (its DEBUG line counted 3 silent doors of 21
  entries). The fix records what each entry can do (swing a door, warp, show a message)
  and, for an entry that can also show a message, waits for it to actually swing the
  door, fade or warp before speeding up; the locked branch never does.
- **An exit's end is the next area's load, not a count of fades.** The same first version
  ended an exit's fast-forward when the second fade since it started had ended (out, then
  the next area's in). Session 36's Mt. Kazai exits do not all fade in through the fade
  flag (`lbl_80347508`): at frame 37672 the fade out ends at 37703, the next area loads
  (38 reads, 3.7 MiB, to 37765) and control comes back at 37766 with no second fade; 12
  frames later control goes again for 151 frames, with two fades of its own. Counting
  fades would have run on into whatever that was. `field_mode_setup` clears `lbl_803473E8` and sets it again when the
  area has loaded, so the fast-forward now ends there (or at the end of a fade that runs
  just then).
- **Test a camera change standing still as well as walking: the follow camera has two
  paths.** The first `--camera-control` changed the follow camera's wanted angle (+0x104)
  and distance (+0xD0) and worked smoothly while Vyse walked, but standing still it did
  nothing (Mac run, 2026-11-24, Crescent Isle village, the same pad file with and without
  the option, captures compared pixel for pixel). Still, `camera_follow_step` takes its
  mode 2, `camera_follow_heading_step`, which writes the pitch only when the heading
  changes and lets the distance only shrink; a low tilt then turned put the eye into the
  back of his head. Forcing mode 3 (the full resolve) fixed that and broke walking: mode 3
  skips the player tracking, so a tilt while he walked left the camera behind. Standing
  still, the option now runs the full resolve inside mode 2 for 45 ticks after a change. The same run found that Z on foot toggles the minimap, so a zoom on Z + stick
  flashed it every time: check what a button does in the game before giving it a new job.
  Z is START there (the title has `controller_read_pads` mirror them). Zoom moved to the
  D-pad, which the console makes the main stick (`controller_update_directions`); with
  the option it no longer walks Vyse on foot.
- **To test a setting that changes the game's numbers on a stretch of a recorded session,
  change it at the stretch's start through the cheats menu, not with its flag.** A flag
  applies from frame 0, so it changes every battle the replay passes on the way. Testing
  the reward rates (2026-11-24, session 40), `--exp-rate 2 --gold-rate 3` at launch scaled
  the replayed battles too, the party reached frame 43,000 with more experience, and the
  first battle of the stretch was a different one. Setting the rates on the menu's second
  page at 43,114 to 43,354, with the 1x run opening and closing the menu the same way, gave
  both runs the same battle at 44,378 (gold +400 against +1,200, Vyse +471 against +942).
- **`--capture` does not show the cheats menu.** The frame is saved in `end_tick_frame`
  (`src/host/vi.c`) before the overlay is drawn, so a capture of an open menu shows the game
  alone; take a screenshot of the window instead (2026-11-24). Also, four-frame `--press`
  taps went unread during the opening's text while ten-frame holds always registered: hold
  a press at least ten frames where the game may not read the pad every frame.

## Retail data and layouts

- **A view whose padding was counted on 32-bit pointers shifts every later field on the
  host; merging the views of a shared record is what shows it.** The idle dimmer
  (idle_dimmer_task, src/engine/draw2d/fade.c) read the active pad's record through its own
  view, `{ void *field_0; char pad4[0x10]; s16 field_14 ... }`, copied from the decomp, where
  the pointer is 4 bytes. On the 64-bit host the pointer is 8, so the test for input
  compared 8 bytes at +0 (held and not_held together, and not_held is ~held, so never zero)
  and read the sticks at +0x18..+0x1E instead of +0x14..+0x1A: the dimmer never dimmed.
  Found on 2026-12-09 while merging the pad record's 33 views into `PadRecord`
  (src/game/include/pad_record.h): this view was the one whose offsets didn't fit. The
  same-code check showed the fix's difference exactly (`cmpq $0, (%rax)` became
  `cmpl $0, (%rax)`, and the stick reads moved from 24..30 to 20..26). layoutcheck's
  `views` check didn't flag it because the record is host-layout and the view's pointer
  member was never read as a pointer. When a view of a shared record has a pointer member
  where the other views have a word, it is a host bug until shown otherwise.
- **When views of a retail table disagree on a member's width, the narrower one is what
  the loader swaps by; a wider read is byte-swapped on the host.** The usable item table
  (item_records) is laid out from its views: +0x1E and +0x1F are two bytes (an element and a
  physical or magical switch, config/game_tables.json), so the loader swaps no halfword there.
  battle_action_item_parameters' own view read +0x1E as an s16, as retail does (lha in the
  decomp's matching source), and got the two bytes the other way round. Found on 2026-12-09
  merging the table's 20 views into `ItemRecord` (src/game/include/item_record.h): it was the
  one view viewmerge.py could not fit. The fix builds retail's big-endian halfword from the
  two bytes; the same-code check showed the one load become two byte loads, a shift and an
  or. layoutcheck's `tables` check did not report it (a read at a variable index into the
  table; not looked into further). A view that viewmerge leaves because a member is wider
  than the shared type's is worth reading before anything else in the merge.
- **On x86-64, an `extern` retail array of 16 bytes or more is taken as 16-byte aligned:
  declare it without its first bound.** Symptom: the first run on a Steam Deck
  (2026-11-24, SteamOS 3.7, the `linux-x64-steamdeck` build) reached the title and crashed
  with SIGSEGV 34 s in, as the field ran its first effect. Cause:
  `matrix_rotation_angles_yxz` (src/game/field/effect_object.c) copies six floats into
  `lbl_80303438`, declared `extern f32 lbl_80303438[6]`. The x86-64 ABI gives a global
  array of 16 bytes or more an alignment of 16, and clang trusts that for an extern
  declaration too, so it copied the 24 bytes with `vmovaps`; the label sits in the retail
  image at its retail address, 8 past a multiple of 16, and the aligned move faults. arm64
  has no aligned vector move that faults, so the Mac and Android never showed it; Windows
  x64 has the same rule. Found with coredumpctl and gdb on the Deck, using the package's
  split debug information (`vmovaps %xmm0,(%r14)`, r14 the label), then reproduced on the
  Mac with `clang --target=x86_64-linux-gnu -O2`. A typedef with `aligned(4)` doesn't
  lower the promise; an incomplete array type (`extern f32 lbl_80303438[];`) carries none.
  `tools/port/aligncheck.py` (in tools/checks.sh) finds every extern declaration of a
  retail label whose address is not a multiple of 16 and whose type is an array of 16
  bytes or more, for x86-64, and `fix` leaves the first bound out: 179 declarations in 103
  sources, and three `sizeof` uses rewritten as the element's size times the count. The
  optimised x86-64 machine code (`samecode.py snapshot --asm --optimised`) then differed
  in 24 of 10,695 functions, by aligned moves becoming unaligned ones and two loops over a
  table no longer bounded by the declared size; the retail data layouts were pinned where
  the bound had decided them (config/data_layouts.json). linkgen now gives the symbols it
  lays out on their own an alignment of at least 16 when they are 16 bytes or more. With
  the fix the Deck ran 1800 frames to the end.

- **When a host layout shifts a block's fields, grep every reader for the raw retail
  offset, not just the ones that use the struct.** The ship task's work block got a host
  layout on 2026-10-09 (`SHIP_WORK_SHIFT`: everything from retail +0x2C on sits 0xC
  later), and three follower tasks read its matrix through a struct that carries the
  shift. Two others built it as `(u8 *)work->object_004 + 0x1d4` and kept the retail
  offset, so their parts got a matrix three floats early and were drawn at the origin or
  60,000 units away: the Draco's bow cannon was missing for six weeks (route 530,
  2026-11-17), and so were four of the Delphinus's parts in every ship battle. A missing
  part is an easy miss when the rest of the ship draws. How it was found: list every model
  draw on one frame in both (oracle.py breakpoints on 0x801E4CB0 and 0x801E7194 in
  Dolphin, a temporary trace in the port); the arenas line up (port = Dolphin +
  0x10937840 here), so the lists matched model for model, and the matrices passed to
  ship_actor_draw_static did not. `grep -n "+ 0x1d4\b"` would have found both
  ([docs/game/ship-battles.md](game/ship-battles.md), "Parts drawn at the wrong matrix").

- **A big-endian unit the port keeps for GX must never meet a host `+=`.** Electrum's
  green ground swirl (pad30, frame ~176,300) drew as streaks and overlapping tiles:
  fn_80230920, compiled from the decomp, scrolls strip texture units with `p[1] +=
  step`, but those units stay big-endian, so the carry ran from the high byte into the
  low one and some vertices landed a whole texture width (0x100) off. A write watch
  armed when the effect's model file loaded named it; the override loads and stores
  each unit big-endian. Nine effect and stage callers scroll through it
  ([case](lessons/strip-scroll-byte-order.md)). When values are off by exactly 0x100
  only where a low byte didn't carry, look for a host add on a big-endian value.
- **Pointer arithmetic wraps at 4 GB on the console; a step meant to vanish there jumps
  on the host.** Leaving Pirate Isle after Valua (Endymion's pad16, 2026-10-11) crashed
  in the field teardown: fn_80101158, fn_801DDCA8, fn_801E8580, fn_801E85BC. That code
  resets a texture-scroll table into its polygon lists. A strip's opcode read as an end
  marker (0 to 5 or 0xFF), and for those fn_801CB460 returns 0x80000000. Added in
  halfwords, that is 0x100000000 bytes, which a 32-bit PowerPC add drops, so the walk
  stays put. On the host, the write landed exactly 4 GB below the list: the fault
  address 0x70885af016 against the data pointer 0x71885aeffc + 0x1A. An lldb callback
  on fn_801E8580 dumping each table's records found it, by matching the low 32 bits.
  fn_801E85BC, fn_801E7E5C and fn_801E8004 now apply the step in 32 bits. The other
  fn_801CB460 callers test `step >= 0` first. The replay reaches the world map, and its
  captures from 44,600 to 47,000 are identical with and without the second two changes.
  Look for an exact 4 GB gap between a fault and a live pointer.
- **A fix to one decomp unit is a fix to its twins; grep for them in the same PR.** The
  second ship battle (Recumen, after the Temple of Pyrynn; Endymion's pad20, 2026-10-18)
  crashed as it set up (route 506) in fn_80127B8C, reading 0x91cf70e8. That is the guest
  address of the actor's script state (+0x1D8, a GuestPtr in the retail-layout actor
  payload) taken as an 8-byte host pointer, plus 8. fn_8014E0B0, the first ship battle's
  copy of the same callback, was fixed in PR #91; fn_80127B8C and fn_80124390 carry the
  same body and the decomp's comments even say "same copy as", but they stayed decomp
  because no run had reached them. `layoutcheck.py heap` can't see these: the callback
  takes the actor as `void *` and reads raw byte offsets. Found from the .ips (the fault
  address is the low word of a guest address, x8 = 0x91cf70e0), reproduced by loading
  Endymion's save outside the temple and replaying his inputs from there (frame 12066,
  same fault and stack), and fixed with overrides of both. A grep of the transformed
  sources for `(bytes + 0x1D8)` read as a pointer finds no other decomp unit.
- **Code that writes a polygon list's texture units must store them big-endian.**
  The torches in the Daccat's Island battle (Endymion, session 30, 2026-11-09, port
  frame 35,600) drew as flickering rectangles on the wall instead of a flame and a
  soft glow. model_data.c keeps the two texture units of each 0x41/0x42 strip vertex
  big-endian, because GX reads them as an array (GX_VA_TEX0 on the stream, stride 6),
  but the fn_8000DB88 override, which steps a quad through the cells of a 4x4 flame
  atlas, compared and stored them as host s16. A cell edge of 0x3F reached GX as
  0x3F00, 63 texture widths, so each frame showed a stretched run of the whole atlas.
  How it was found: an aurora draw trace keyed on the texture's dump name (128x128
  hash 03ac5414890246bc) printed the TEX0 array with host-order units (`ff00 3f00`)
  in the heap, changing in steps of 0x40 between frames. lldb couldn't attach
  (Developer Mode is off on the Mac), so the trace made the array's page read-only
  with mprotect and printed a backtrace from the SIGBUS handler on the first write:
  fn_8000DB88, called from fn_8022642C, every time. The override now loads and stores
  the units big-endian, as fn_801E89D0's texture scroll already did. A replay of all of
  session 30 that flagged texture arrays reading as byte-swapped and watched them for
  writers found no other writer.
- **A new gameplay system is a family of units that never ran; play it through a full
  round.** The first ship battle (Baltor, 2026-10-09) crashed as it started and then at
  each step after: the scene camera's record, the ship task's work block (every field
  0xC later on the host, `ship_work.h`), the ship presets' byte order (no weapons), the
  battle menu record (spirit read as 0, every cannon greyed), the crew table's task
  pointer torn by a halfword store at retail +0x04 (`crew_entry.h`), a host pointer read
  as an s32, and the ship's aux block taken for a host struct. The menu worked before
  the first turn ran; the turn reached four more. Full case:
  [lessons/first-ship-battle.md](lessons/first-ship-battle.md).
- **Records reached only through pointer tables keep the disc's byte order; when a
  number read from one is a byte-swapped plausible value, curate the records.** No unit
  declares the 73 ship-battle effect records at 0x802E6054, only the pointer tables to
  them, so datalayout.py swapped nothing in them, and an effect number of 11100 read as
  0x5C2B0000 and crashed fn_80153790 in a longer Blackbeard battle. Case: "An effect
  number read in the disc's byte order" in
  [lessons/first-ship-battle.md](lessons/first-ship-battle.md).
- **A model file can carry more chunk kinds than the converter knows; warn on every
  unknown one and add a converter when a scene first reads one.** The ship battle's
  scripted camera samples an NCAM camera motion, which the model converter left
  big-endian: its frame count 500 read as 0xF4010000, so every sample landed on the
  last key and the camera sat inside a ship. Case: "A camera motion left in the disc's
  byte order" in [lessons/first-ship-battle.md](lessons/first-ship-battle.md).
- **A `void *` member in a record the game allocates as words is 4 bytes late and
  stretches the stride; check every view of a heap list against the code that
  allocates it.** fn_8015635C read the route entries (0x58-byte records of words,
  fn_80148BE8) through `void *` members, so every ship lane was built with a frame
  count of 0. The extrapolation then wrote twice the first sample over it, and Little
  Jack sat at (300, 50) instead of (150, 25), out of the menu's view. Found by comparing
  the menu with Dolphin from the same card, then the player's position, then
  watchpoints. Case: "Little Jack at twice its place" in
  [lessons/first-ship-battle.md](lessons/first-ship-battle.md).
- **A replay that runs past the scene it was written for keeps pressing buttons there;
  end it, or hand the pad back, before calling what follows a bug.** After the
  Blackbeard battle the world map looked stuck under Little Jack: the replay's Down
  presses meant for the results screens had picked the D-pad's camera view from below
  the ship (fn_800C56AC, view index +0xE6). Up twice restored it.
- **A one-frame glitch needs every frame captured, in the port and Dolphin, from a
  card that still matches the replay.** A black frame with a white block flashed before
  the Blackbeard battle's shatter (frame 6,571). fn_80101828 captures the finished frame
  for the shatter (fn_80226D14) with the copy's clear, and the port presents the EFB as
  the frame ends; Dolphin shows the frame as drawn. The battle starts now capture
  without the clear. Case: "A black frame before the shatter" in
  [lessons/first-ship-battle.md](lessons/first-ship-battle.md).
- **A capture drawn back in the frame that made it shows stale texels on the port.**
  Endymion saw a white square over about a quarter of the screen for one frame as a boss
  battle started on the world map (session 35, 2026-11-13). Capturing every frame from
  29,560 to 29,760 and ranking them by mean brightness found frame 29,589: the sky and the
  boss's dark vortex were flat white, black and dark green blocks; 29,590 already showed
  the shatter, drawn correctly. Removing the capture (skies_capture_frame_kept) left the
  blocks, and so did processing GX inline and copying without the padded path; the
  textures bound were the same as on 29,588 and none changed in RAM. A backtrace on every
  draw after the capture found fn_80101828 -> fn_80097B0C, whose state 1 draws the
  transition template (lbl_802F60B0) once, textured with the capture, at the far depth, so
  it shows only where nothing nearer was drawn: open sky. Its texture coordinates and
  vertices dumped as expected (a 640 x 480 grid over the capture's 640 x 480), so on the
  console it puts the frame back where it was. On the port it sampled stale texels;
  without the draw, 29,589 shows the scene and the shatter is unchanged. Why a capture
  sampled in its own frame is stale is not settled (aurora's pass order is the suspect).
  The Blackbeard flash below probably had the same draw for its white block. Fix:
  src/game/field/fn_80097B0C.c leaves the draw out.
- **Reach a point in a played session by chaining its sessions' replays from the
  oldest card you hold.** A replay writes its saves to the card as the session did, so
  each run leaves the card the next session started from. Endymion's card had moved on
  past the start of his Valua sessions (2026-10-10). The card the Blackbeard replay used
  (taken before pad8) replayed pad8, then pad9, then pad10, with every `--trace-pos`
  line equal to his own (15,290, 1,421 and 11,386 lines). From there `--autopilot` with
  `at FRAME` takes over anywhere: the sewer bosses at 10,155 and 14,069, or the sewers
  with a `FRAME 32 0x80310BBC &~2` line ending the no-encounters cheat. Dolphin doesn't
  follow pad10, though: its walk leaves the port's between frames 1,050 and 1,060 in
  Lower Valua's inn basement. Zeroing the C-stick or the triggers, or shifting the
  recording a frame either way, changed nothing. Not chased yet; pad11's cutscene input
  matched Dolphin to frame 8,400.
- **A curated host layout only takes effect where linkgen gives the object its own
  storage, so check that a curated object no unit names is still laid out on its own.**
  Flying south from Pirate Isle, the port crashed at frame 2,432 (SIGSEGV at pc
  0x91a8be44) as a sky fish school came into view: `fn_80296130` called the render
  dispatch's model callback, `lbl_80346A18->callback`, and the callback was garbage. A
  temporary check after each call in `fn_80296130` showed the callback changing by 8
  after every `fn_802960FC`, the step that moves the vertex stream state's pair cursor
  (`lbl_80345770` +0x00) on by one 8-byte pair. The dispatch `lbl_80345760` is 0x10
  bytes at retail and 0x18 on the host (three words, then an 8-byte function pointer
  at +0x10), curated in `config/data_layouts.json`. But no unit names it: only
  `lbl_80346A18`'s .sdata initializer points at it. linkgen gave own storage only to
  the names units link against, so the dispatch stayed at its retail place in the image,
  0x10 bytes before `lbl_80345770`, and its callback's 8 bytes were the stream state's
  first two words. Every model drawn with an input stream (`fn_8029638C` with an input
  record, as the fish's `fn_80293544` draws are) stepped the cursor over the callback.
  linkgen now also lays out on its own any retail_data entry with a larger host size
  that no unit names (this one and the CARD library's `lbl_80318360`, which the port
  replaces). Endymion had caught sky fish by hand without a crash: only a fish with an
  extra animation is drawn through the stream, and a school decides which kind its fish
  are (docs/game/world-map.md), so a crash-free area says nothing about the next school.
  After the fix the fish, the island and the storm clouds match Dolphin
  frame for frame on the same input (mean pixel difference 1.0 to 9.4 at frames 2,300 to
  2,800, the larger ones in the drifting clouds).

- **Generate `config/retail_data.json` only from a freshly configured units-only
  build:** `cmake --preset units-only && build/venv/bin/python tools/port/datalayout.py
  generate --build build/units-only`. Where the units' views of a table tie, the stale
  or differently ordered build picks another declaration and can change the swap. On PR
  #15 the Mac's long-unconfigured build picked other declarations for a dozen symbols,
  and for `lbl_802EBA00` and `lbl_802EE040` a different swap and host record size (0x10
  against 0x18 bytes); the tie hid a real conflict, fn_801BA9CC reading three text
  pointers per record where two overrides declared one. Curate such tables in
  `config/data_layouts.json` from their readers: a "conflicts with" note in the file is
  a real disagreement between units, not noise.
- **Regenerate after every curated layout change, before building.** A curated layout
  that grows a table (the light registry, 0x60 to 0x80 host bytes) does nothing until
  `retail_data.json` is regenerated, and an override that clears the new size overruns
  the neighbour laid out after it (PR #13: the clear of the light registry
  `lbl_80309E88`, fn_8006B71C, zeroed controller 1's pad pointer, and battle stage load
  crashed reading input; a hardware watchpoint under lldb found the writer).
- **Check a surprising retail pointer against the DOL before building on it.** The
  loader once mapped an address at a table's end to one past the table even when
  `symbols.txt` starts the next object there, so `lbl_80346858` seemed to point at
  the handler table instead of the string "/field/ts000110.gvr"; an override then
  rebuilt a nonsense name from the wrong bytes and the results screen lost its texture.
- **A retail table the decomp declares `u8[]` stays big-endian.** The swap program
  only knows the types units declare. The map marker's frame table (`lbl_802E3B88`)
  was passed on as an opaque pointer, so its texture key 2 read as 0x200. An override
  that hands such a label to a reader must declare its real record type.
- **A record walked as halfwords past its declared fields stays big-endian there.** The
  shop list builder fn_801AB580 declares the shop record as one s16 at +0x08 and pad,
  then walks 48 item ids from +0x08 by halfwords; the swap program swapped only the
  first. On the host the walk also started at the record's retail start, so it read the
  items from the resource pointer. Curate such a record's layout from the reader's walk,
  not its struct.
- **The converse: a string the decomp declares as words is swapped as words.**
  fn_801D66D4 copied the path "/field/Sprite00.mld" (lbl_802C4478) as a struct of five
  u32s, so the loader swapped it, the model load failed and the field menu crashed on a
  null model. Declare a copied string as `char[]`, even in a struct.
- **Survey the unswapped tables, not one reader at a time.** Every retail data
  symbol that no swap covers and that no unit declares wider than bytes stays in disc
  order. Listing those whose disc bytes look like floats or halfwords found the battle
  placement points, an effect's two curves and MusyX's sine table at once. Declare
  the type in an override that reads it, or curate the layout when the reader is a
  decomp unit. Records passed on opaquely count too: the box face tables
  (lbl_802F89E0, lbl_802F8A00) are `u8[8]` records to their users and s16 corner
  indices to the helper they hand them to (fn_801C81DC).
- **A pointer the decomp passes as `u32` loses its high half on the host.** The ASan run
  stopped as the world map opened (~34500) with a SEGV at 0x4585EB78 in fn_8016DBAC:
  fn_800D1630 passes &route->position_038 to fn_8016E1D8, which the decomp declares
  `int fn_8016E1D8(u32 value)` and hands on as a u32, so fn_8016DBAC read the position
  from the pointer's low half (MEM1 sits above 4 GiB on the host). fn_8016DBAC also writes
  an 8-byte cell into the caller's single u32 local. Grep a callee's definition when a
  caller passes `&field`: a `u32` parameter there is a truncated pointer.
- **A host-layout record read through one raw-offset view reads plausible values.**
  fn_80026B20 read the command menu's selection from the high bytes of its host
  pointer (0) and the mode from the count (7). Nothing crashed until a branch the real
  values never take returned a null sprite group. When a crash follows a value that
  "should not happen", check every view of that record for a raw retail offset.
- **A decomp unit that only passes a record on can still read it at host offsets.**
  Fina lay turned against the escape pod's wall because fn_801E78C8, a plain decomp
  unit, declared the motion header's node data `u32 *`: on the host its flags came from
  the node data, no kind matched, and the pod's root-node sample that fn_800A0028 poses
  her by came back empty. The overrides around it were right. Compare the values each
  function returns with Dolphin's (break at entry, then at the caller's return address)
  and follow the first empty or different one into the callee, overridden or not.
- **A script command's parser and its handler must agree on the payload's widths.**
  fn_801FA630 fills the jump command's 0x90-byte payload at retail offsets, all 4-byte
  words; the jump handler fn_801621D4 declared its flag words at +0x2C and +0x5C
  `void *`, so on the host it read the height and destination 4 to 8 bytes late. The
  arc's pow() of a negative base gave NaN and Vyse's rope slide drew nowhere. Find the
  actor first (diff the payloads both draw functions get, matched by the id at +0x17A),
  watch its first bad field under lldb, then dump the handler's inputs in both.
- **A word retail stores whole and others read as halves must be stored as halves.**
  fn_80222C80 stored a collision volume list's u32 key (mask in the high half, id in the
  low) with one store at +0x10; every reader takes the mask as the u16 at +0x10, which
  on the host held the id. No list matched a mask, so the solid objects (mask 0x4800)
  never pushed the player out and he walked through the closed cabin door into the next
  scene. Positions traced each frame against Dolphin's found it: they agreed to the
  frame the door should have stopped him, and after the fix for all 588 frames through
  both doors. The scripted route had come to depend on the bug (it never pressed A at
  the doors): a route that works only on the port is a bug report. When one unit writes
  a field as a word and another reads part of it, check both widths.
- **A colour built as bytes and read as a word: fix every producer, not the ones in
  view.** The emitters read 0xAARRGGBB words, so a producer writing alpha, red, green,
  blue in memory order puts the alpha in blue (a fading white effect draws opaque
  yellow); the first were fn_800A9D24 and fn_800A1BA4 (PR #12), which faded the sprite
  quad's colour by byte address and drew coloured bars over the opening text and a flat
  cream logo flash; then four rounds of fixes, overrides first, then plain decomp units,
  then the line emitter's callers:
  [docs/lessons/argb-colour-producers.md](lessons/argb-colour-producers.md).
- **A value read at another width than it was stored at reads another part on the
  host; sweep for it with `layoutcheck.py endian`.** fn_8002EB4C's halfword pair, read
  through a copied word, was one of a class; the sweep found seven more, among them 14
  selector initialisers whose `u8` arrays were swapped as words:
  [docs/lessons/byte-order-sweep.md](lessons/byte-order-sweep.md).
- **A field record's parameter-list payloads are in host order by words.** A retail
  halfword of a payload sits at offset ^ 2 (bytes at ^ 3), so the frame tables and
  keyframes (fn_800D5584, fn_801DD8EC, fn_801DD7D8) read the wrong fields and the
  animated textures never moved. Check every reader of a converted payload for halfword
  or byte fields: [docs/lessons/byte-order-sweep.md](lessons/byte-order-sweep.md).
- **Colours built through union bytes or byte pointers are the same class as the
  emitters' ARGB words.** The radial ring (fn_800B45D4, fn_800B2EEC, fn_800B2588) and
  fn_8011FC10's particles drew blue from the alpha. Name the channels by significance
  (`a << 24 | r << 16 | g << 8 | b`), and change every reader of the same word with its
  producers: [docs/lessons/byte-order-sweep.md](lessons/byte-order-sweep.md).
- **GXColor goes to the SDK by pointer in retail and by value on the host.** The
  PowerPC EABI passes a struct argument as a pointer to a copy, so decomp units that
  call GXSetChanMatColor, GXSetFog and the like declare the colour `void *` or `u32 *`
  and pass `&color`; the bridge takes GXColor by value, so the colour came from the
  pointer's low bits (fn_80296B60, fn_802968BC, and fn_800D208C's linear fog). Pass
  the bytes (r, g, b, a in memory order) by value; grep every caller of a bridge
  function that takes GXColor for a pointer argument.
- **Define a function variadic where its callers call it variadic.** Apple's arm64 ABI
  passes variadic arguments on the stack, so fn_802182F4, which named the (kind, mode)
  pair its callers pass variadically, read a kind of 0x20 from x2 and crashed after
  Antonio's scene; fn_80157530 had the same mismatch with sprintf:
  [docs/lessons/variadic-arguments-arm64.md](lessons/variadic-arguments-arm64.md).
- **A 32-bit value that is already a guest address must not go through GUEST().**
  The file request handle from fn_801CC1B4 is one (`request_queue.h`); store and pass
  it unchanged.

- **A Ninja texture list keeps retail layout wherever it goes, and so does any record
  that embeds one.** {entries, count} with the 12-byte name records' guest address, each
  name's +0x08 word the guest address of a 0x18-byte cache record. fn_801DDF48 (the
  sample grid of a field effect's texture animation) and fn_801DDC48 declared the links
  as pointers and crashed the scene after Antonio's battle; the "Eff_ScreenFX1" render
  record (screen_fx.h) stored its list as {host pointer, count}, so the cache read the
  pointer's high word as the count. Grep a unit's callees for fn_80299040, fn_80298ED0
  or fn_802978F4 and check the list it hands them.
- **Raw-offset macros hide pointer slots from the heap check.** fn_801E5F8C read the
  actor's +0xE8 and +0x1B0 slots as `*(T **)((u8 *)obj + off)`, which reads the guest
  address plus the next slot on the host; layoutcheck's heap check follows typed
  fields only. Grep the decomp units for `**)((u8` casts at actor slot offsets:
  [docs/lessons/actor-slot-width.md](lessons/actor-slot-width.md).
- **When one override of a family stores a guest address, check its siblings store one
  too.** Upper Valua crashed a few seconds after Galcian sends for the Imperial Rail Car
  (Endymion's pad11, 2026-10-10): fn_80222838 faulted at 0x1c4f8114, called from
  fn_8010AC00 for an actor whose +0x1BC model descriptor is a collision volume list
  (retail layout). The fault address was the low half of the actor's host +0xB4. An
  lldb watchpoint on the descriptor's +0x28 word (guest 0x918f85a8, set once MEM1 was
  mapped, at the first fn_80101828) caught the writer: src/game/field/fn_8010AE90.c, the
  route task for an attached model, whose header said the descriptor's +0x24/+0x28
  "keep the decomp's view". It stored 8-byte host pointers to the actor's +0xB4/+0xC0
  vectors, so +0x28 held the low half of the first and +0x2C..+0x30 got clobbered. Its
  sibling fn_8010092C has stored `GUEST(&route->vec_B4)` there since batch 1. Storing
  GUEST() fixed it; the replay reaches the rail car and matches Dolphin at 11 frames
  from 3000 to 8400. layoutcheck's heap check missed it because it doesn't follow an
  object reached through another record's slot, and the override's own record type
  wasn't marked as the volume list.

- **A missing model can be a NaN in its actor; diff the actor before tracing the draw.**
  The Little Jack was not drawn on the world map (port ~34520). Its actor's +0xB8 sway
  was 0xFFFFFFFF in the port and 0.0147 in Dolphin: fn_800D1324 read the sway divisor at
  the retail stride (`mode << 5`) from ship records lbl_802E1154 that datalayout had
  given 40-byte host records with their floats in disc order (one unit declared a
  pointer), got 0, and 0/0 is NaN. Curated at retail layout, the ship draws and sways in
  step with Dolphin: [docs/lessons/world-map-ship-nan.md](lessons/world-map-ship-nan.md).
- **Raw-offset views of a task read slot 0 at retail +0x24, inside the host header.**
  `POINTER_FIELD(task, 0x24)` in fn_80099F28 read the unused word plus half of slot 0
  (host +0x28) and crashed the cabin at ~31000; a grep found 25 units of the shape, and
  the heap check now follows values passed to a parameter declared as the actor:
  [docs/lessons/task-slot-offsets.md](lessons/task-slot-offsets.md).
- **Sprite data in the DOL stays big-endian unless something declares its words.** The
  world map's HUD (altitude, camera and sailing panels) draws sprite groups from
  0x802E7160..0x802E8E84: texture records, 0x34-byte entries and 0x1C-byte groups, all
  words (floats, -1 keys, counts, 0x78000040 colours, retail addresses; read in Dolphin).
  The units name them as `u8[]` or only by two origin floats (fn_800EECA8), so 1,865 of
  their words had stayed in disc order. Curate such a range as words
  (config/data_layouts.json, 66 symbols) when a new HUD first draws.
- **`#pragma fp_contract on` in an override does nothing; write `#pragma STDC FP_CONTRACT
  ON`.** A one-line test (`a*b+c` with `-ffp-contract=off`) compiles to `fmul` with the
  CodeWarrior spelling and to `fmadd` with the standard one. Only the `fp-contract`
  transform rewrites the pragma, and overrides are not transformed. 75 overrides had
  copied it from their decomp unit and rounded those expressions twice. On 2026-10-08
  they were rewritten (108 pragmas; fn_8000CFFC went from 0 fused multiply-adds to 2).
  The route's RNG stayed identical to main through 34,600 frames, and one capture
  (10,500) moved 558 pixels by at most 12 levels (decision 0013).

- **An inline helper in a header fuses multiply-adds only if the pragma is on where the
  header is included.** `sprite_quads_draw` (sprite_quads.h) computes each quad's depth
  as `z + step * i`. Its three users (fn_801D4A2C, fn_801D4C9C, fn_801D4F54) each began
  with `#pragma STDC FP_CONTRACT ON`, above the include, so the helper fused. Merged into
  `src/engine/draw2d/sprite_group.c`, each function kept its pragma around its own
  body, but the include had moved to the top of the file, where fusing is off, and the
  helper would have rounded twice. The same-code check caught it on 2026-11-15: the
  helper's hash changed, and its difference was the multiply and add trading registers
  (how an unfused and a fused multiply-add differ at -O0 on x86). The include now sits
  between its own ON and OFF. Putting the pragma inside the header would be wrong the
  other way: the OFF after the helper would switch fusing off for the rest of any
  includer that had it on.

- **A task's `u8 pad[0x28]; T *value_28` is retail slot 1, which the host keeps at +0x30.**
  The card menu's display tasks keep their 0x6C-byte panel record in slot 1 (retail
  +0x28); the first card_menu.h macro read slot 0, and three of four override batches
  copied it. Count retail slots from +0x24 in steps of 4; host slot k is at +0x28 + 8k
  (task.h): [docs/lessons/task-slot-offsets.md](lessons/task-slot-offsets.md).
- **A block saved whole needs its widths from the units, checked against Dolphin's
  memory.** The save image converts lbl_8030B7F4 scalar by scalar; the width map built
  from layoutcheck's recorded accesses missed the characters' element experience (a word
  array inside the 0x5C-byte record array), and a save's bytes compared with Dolphin's
  memory at the same point showed 32 reversed bytes there. Details:
  [docs/lessons/save-image-byte-order.md](lessons/save-image-byte-order.md).
- **Aurora's CARDSetBasePath reads past the game code.** `get_card_region` takes
  `strlen` of `aurora::g_gameName`, a `char[4]` with no terminator, so every ASan run
  with `--card-dir` stopped at boot with a global-buffer-overflow (card.cpp:24) while
  release runs worked. `--card-dir` is aurora's user folder now, whose `USA/Card A`
  CARDInit takes with the literal "GEAE".

- **A symbol declared only as bytes is copied unswapped; when everything of one kind
  vanishes, check the shared root data first.** The title and attract scenes drew no 3D
  models (PR #12): `lbl_803007C8`, the identity matrix at the base of the matrix stack,
  was declared as bytes, so its 1.0 floats read as tiny denormals and every model scaled
  to nothing. The boot screens' vertex data `lbl_802F911C` (`char[]`) put the Sega logo
  on black the same way. Both are curated in `config/data_layouts.json`; PR #12 counted
  703 initialized retail symbols still declared as plain bytes.
- **A declared byte structure keeps its bytes, whatever the annotation says.** The title
  showed a solid red background where retail has blue sky (PR #12): `datalayout.py` let
  a `data:` annotation override a structure of bytes, so `GXColor` globals such as the
  frame fade colours were swapped as words, RGBA to ABGR. The annotation saw a word
  because CodeWarrior copies a 4-byte struct with one `lwz`. Red where blue belongs, or
  alpha on the blue channel, is a swapped colour.
- **A value whose two bytes look reversed is a swap bug; where the units disagree on a
  table's type, curate it, and then audit the class.** New Game equipped item 0xCC00
  instead of 0x00CC (commit ac8756d): `lbl_802C4860`, six 0x98-byte records mixing
  bytes, s16, s32 and f32, had only two of its s16 runs swapped, because its readers
  disagree on its type and the generator's pick can't be trusted. An audit of every
  table whose views conflict curated 14 more (commit c0280ed: prices, special moves,
  ship and crew stats), none of which had shown on screen.
- **A huge number that is a small one times 2^24 is byte order, and a raw copy hides a
  disc file from the converters.** After the second battle the results screen showed
  "Next" as 67108859 for Vyse and 83886075 for Aika (0x04000000 - 5, 0x05000000 - 5) and
  nobody levelled up (PR #25): fn_801F01E4 copies the growth file into a .bss table with
  a plain memory copy. An override converts the experience words (s32[6][99]) and skill
  grade halfwords (s16[6][6][6]) after the copy, from the layout its readers give.
- **Fixing data opens code paths that never ran; when one crashes on how a shared
  structure is read, survey every reader before the next run.** With level-ups working,
  the second battle's results screen crashed in fn_800E7934 (with none, it had drawn
  tinted red): it read a sprite group's entries word through a host-pointer view where
  the group keeps a guest address. The survey (PR #27) found 27 more units reading
  sprite groups through host-pointer views, 13 reading the resource root table at retail
  byte offsets, three payloads that disagreed with the code creating them, and
  model-file views of the same kind.
- **A chain inside retail-layout data holds guest addresses at every link.** The
  battle's screen-capture sprites crashed (PR #17): fn_801D4A2C, fn_801D4C9C and
  fn_801D4F54 walked the sprite group and its texture-list chain as host pointers.
  Convert each hop.
- **When one decoder of a family has the bug, fix the family.** Getting the field
  running after the first battle, 18 field-script command decoders read the script
  cursor, a guest address, as a host pointer; all 18 were overridden in one sweep.
- **Integer types truncate host addresses wherever they carry them: returns, arguments,
  sums and address tricks.** Entering the first battle faulted at 0x85859704:
  fn_80077B88 returns the enemy table's address as an int (decision 0010 followed). The
  sound manager passed a stream's path through a 32-bit integer (a crash in
  fn_802159E0); three MusyX sums (song arrangement, stream buffer, voice-mask rows)
  passed a pointer through a `u32` (commit 8b9aef8); fn_8026EEB0 and fn_8026E41C read an
  ADPCM header's first byte through the uncached mirror as a big-endian word (commit
  0f023d9). GameCube address tricks (uncached mirrors, `| 0x80000000`, `& 0x1FFFFFF`)
  all assume 32-bit pointers, and clang won't always warn: find them by type and rewrite
  them mechanically, not at crash sites.
- **A pointer-typed field in a retail-layout struct moves every offset after it, and the
  stride.** Script handlers read past the curve-entry array (commit 8ca3d52): they
  allocate and fill 0x30-byte entries, but two readers declared the gate word at +0x2C a
  pointer, so their entry was 0x38 bytes. It is only tested against zero; it stays a
  32-bit word.
- **Reconcile every view of a shared object into one header before converting any of
  them.** The message window corrupted its own node list (commit fc9a023): on the host
  one unit reset half the list head, one moved the cursor onto the list head through an
  8-byte pointer at +0x24, and one wrote a node's colour over its second link. Retail
  tolerated the disagreeing declarations only because every view had the same size. Now
  one view: the selection object a guest address, the list at +0x40, a node's colour at
  +0x10. New Game's dialog boxes (PR #12) cut off the speaker's name the same way:
  fn_8010C5BC declared a pointer `u32` and read the text node 4 bytes early, and
  fn_8010C0E4 and fn_8010CC74 put the name at retail offsets in a host-layout object.
- **A caller can use a return value the callee's decomp source hides.** The dialog
  dropped its body text (PR #12): fn_801E31B4 is `void` in the decomp, but its caller
  uses the value retail leaves in r3; the override returns the pointer. When a caller
  uses a result from a `void` function, check r3 in retail.
- **A void function's r3: when the callee has no side effects, the port's body is a
  bare `ret`.** A battle froze when an enemy called an ally (2026-11-16): the called
  enemy's first turn never ended. fn_8008210C is `void` in the decomp ("evaluate
  fn_80081FEC and drop the result"), but on the console fn_80081FEC's result is still in
  r3 when it returns, and all three callers read it through a cast as the acting
  command's resource byte. fn_80081FEC only reads tables, so clang dropped the call and
  compiled fn_8008210C to `ret`: each caller got whatever w0 held. In the enemy action
  task (0x80087074) the byte decides whether to re-read the command's +4 after the
  action ran (summons, bytes 0x2B and 0x40); it never matched, so the caller's slot
  record `lbl_80309730[4] +4` kept the old target 0 instead of the new slot 8. The
  CALL CHARA task (0x80059788) reads that byte: it attached the new enemy's records
  to slot 0's piece, so the called Tsurak's character got id 0, slot 8 had no
  character, and fn_800214FC's fallback judged slot 8's readiness by Vyse's body,
  which sat in its being-hit state. The attack's state 11 waits for
  fn_8007FFE8(8, 7), whose 240-frame fallback is off in phase 4, so the battle sat in
  phase 4 for good. Found with lldb on the s35-sail battle with slot 4's command
  written to Call Allies (no HP cheat): a breakpoint on the CALL CHARA task logged
  `slot 0 … MA000.MLD`, the registry showed two characters with id 0, and `objdump`
  of fn_8008210C showed the `ret`. The same wrong byte also fed the target's reaction
  (fn_8008CDA8: bytes 5, 6, 0x2C and battle_action_reverses_value) and party
  retargeting (fn_8008571C: 0x1B, 0x1C, 0x2F) in every battle. Disassemble a `void`
  function whose result a caller uses; returning the callee's value fixes it.
- **Decide per object whether it is retail-layout or host-layout, and convert every
  writer and reader of it in one change.** The decomp's MusyX hardware layer indexed the
  voice array at the retail 0xF4 stride, but the voices are host-layout objects, so
  bogus voices were linked into a studio list (commit 53d26d0); those units now use the
  decomp's MusyX types, checked equal to the vendored sources' layouts. The converse
  (commit fe36d57): fn_800D99B4 stored host pointers into ground-pool nodes that
  fn_802233EC read as guest words.
- **Only memory in the guest arena has a guest address.** The trail effect's render
  context lived on the stack but had to be stored in a 32-bit guest-address slot; it
  moved to a game-heap block (commit c0280ed).
- **The decomp's matching proves instructions and relocations, not literal values.**
  Characters lay twisted, banners tore and the soldiers' crystals vanished once
  animation ran (PR #12): the six Euler rotation helpers (fn_80292000 to fn_80292A60)
  write 0.017453292f (degrees to radians) in the source, but each one's retail `.sdata2`
  constant, read from the running game in Dolphin, is 2π/65536 (Ninja angles are 65536
  units per turn), so every joint rotated about 180 times too far. The `retail-literal`
  transform makes each such literal read its retail constant. When a value is off by a
  clean factor, check the literal against the retail label it binds to.
- **A byte-order bug in a lookup table doesn't crash, it turns behaviour off.** The
  layout checks (PR #38) flagged three event dispatch tables and two callback tables
  still in disc order: no lookup matched, so 22 handlers never ran, off the opening
  route. The same sweep found 79 tables with wrong field widths (some filename strings
  swapped as words) and 62 overrides with pointer-array strides or half-stored pointers.
  Afterwards the CI allowlist held no known bugs, only 19 reviewed host-only views; a
  24,000-frame ASan run was clean and all 13 checkpoint captures byte-identical.
- **An override that copies a unit's pointer-bearing .data into host statics breaks the
  readers that expect the retail layout; read the retail image's labels instead.** The
  world map's Map / To Bridge / Save panel (fn_800D7B28) crashed as it opened, SIGSEGV
  at 0x15 in `sprite_quads_draw` (reached from fn_800D8214). Its override declared the
  six sprite groups as host statics whose texture and entry fields were 8-byte
  pointers, but the drawer (fn_801D4F54) reads every group in retail layout with 4-byte
  guest addresses, so it took half of one pointer as an address. lldb gave the frame,
  and the group's first two words, read as guest addresses, gave the fault address.
  The groups are the unit's own .data (lbl_802E1468 .. lbl_802E2838); the retail image
  holds them with the addresses in place, so the override now declares those labels
  with `sprite.h`'s types and regenerates `config/retail_data.json`. The panel never
  opened before, so a press route (Z on the world map) is the only way to reach it.

## Disc data

- **A hook on "where the field publishes a file" must cover the streaming loaders too.**
  The first `--map-objects` test (2026-11-18) edited `a005ba`, the Lower City inn's
  basement: `--verify-maps` said "edited and playable" and the log showed the file
  captured, but no "plays" line came and nothing moved. Temporary logs in
  `skies_map_objects_capture` and `skies_map_objects_publish` showed the capture's file
  pointer never reached publish: the rooms a house loads are taken from a background
  load by `route_loader_machine` (`finish_pending`), which wires and spawns them itself,
  and `map_cell_loader_task` does the same for map cells; neither goes through the three
  `field_data_*` publish paths that were hooked. Hooking both made the edit play. Rule:
  a model file reaches the field by `model_load_take_background` as well as by the
  synchronous loads; grep for both when hooking file arrival.
- **An object added to a map spawns but is drawn only when a ground reveals it.** The
  copies added to `a005ba` (a save point, keys 1299/4199, and an NPC, key 3999) got tasks
  (a temporary log in `field_record_spawn_object` showed selectors 11 and 12) but never
  appeared, in any spot, with a new id or the original's. Ground 0 of the parent map
  `a005b` has a `reveals` list naming the room's objects by key plus 0x80000000
  (1200 as 2147484848); adding the new keys there made both appear. See
  [map-objects.md](map-objects.md), "Add an object".

- **A disc file a unit loads whole with `file_load_whole` stays big-endian unless its
  load site converts it; check every such load when a game system misbehaves by width.**
  Session 37's Vigoro battle (route 530, frame 42,079) with `--easy-battles`: Vyse's
  Moonstone Cannon in round 1 was followed by a blank move banner that hit the party for
  the MC's own 17,270, then a second "MoonStone Cannon" round for 17,270 before Draco sank.
  Cause: ship_route_file_load (0x8015C644) loaded the enemy's AI rules, field/r530a.tec,
  with `file_load_whole` and nothing swapped them, so ship_ai_evaluate_rule (0x80145844)
  read every s16 byte-swapped. Rule [0][0]'s play {cannon, weapon unit 3} gave unit 0x300;
  ship_enemy_fill_play_record (0x80143734) then read the weapon's sub-kind from far past
  the enemy's units (0xFF), ship_apply_played_card fired nothing, the enemy's side list at
  table +0xA24 came out empty, and ship_battle_setup_sides (0x8015C1E4), seeing side byte 0,
  played the party first and handed the party's MC list to the enemy's side. Rule kinds 1
  to 9 read as 256 and up and never matched, so every ship battle's enemy played only
  rules with kind -1 or 0 and weapon unit 0 as written. Found with `--trace-fn` on the
  turn's functions (the side entries' bytes at each copy), then the card's owner bytes
  `00 03`, then the disc's r530a.tec decoded (all 63 `.tec` files are AKLZ halfwords
  ending in {-2, -2}). Fix: the load converts them (`skies_ship_rules_to_host`); the same
  replay then plays Draco Cannon first, the MC sinks Draco, and the results show at
  44,140.

- **The dialog box's speaker name is wrapped in Shift-JIS brackets; strip them before
  matching it.** The first `--lip-sync` run on 2026-11-15 never opened a mouth: the
  MessageWindow's `name_56` holds 0x81 0x73 "Vyse" 0x81 0x74, not "Vyse", so `strcmp`
  against the speaker table never matched. Found by logging the name's bytes on the Mac.
  `skies_lip_sync_note` now skips leading double-byte characters and accepts the name when
  it ends there or a byte 0x80 or above follows; after that 57 of Vyse's and 15 of Aika's
  open-mouth frames on the opening route matched.

- **Two CMPR paintings of the same face differ in more than the change.** The disc's
  neutral faces and their open-mouth versions (Vyse `tk000000` and `tk000115`) were
  compressed separately, so besides the mouth they differ by more than 24 levels in
  scattered texels around the eyes. Every changed texel taken as "the mouth" made the box
  the whole face: the pasted version swapped surprised Vyse's eyes for neutral ones on
  every open frame, and the painted version's drift check had nothing left to compare
  (edge 0.0, 15 of 17 faces failed). Keep the largest connected region of the difference:
  the boxes became Vyse rows 71 to 119 of 128, Aika 78 to 122, Fina 75 to 105, Enrique 79
  to 117, all below the eyes, and 17 of 17 faces passed (`mouths.py largest_region`).

- **A texture's replacement name can be worked out from the disc, without running the game.**
  aurora (like Dolphin) names a replacement by XXH64 of the texture's base level as bound;
  the game binds the GVR payload of each `.mld` texture archive entry unchanged, so
  `tools/textures/pack.py index` hashes the decompressed archives: 88,329 entries in 1,778
  model files, 20,817 unique names, in about five minutes of pure Python. Checked on the
  Mac on 2026-10-22 against a `--dump-textures` run from the Lower City Port save: 151 of
  180 dumped names predicted, CI4 included (with `$` for the palette); the 29 misses were
  26 font glyphs (24x24, I4) and three large RGB5A3 menu images, none from a model file.
  Field `.mld` files are AKLZ-compressed, and the AKLZ stream starts at +0x10 (above).

- **Check a converter change over the whole disc, not the route.** `--check-converters`
  runs every converter over every file of its format and hashes the result: about
  21,000 conversions (8,841 models, 846 battle archives, 1,285 stage command
  buffers, 589 MusyX banks, 258 scripts) in 15 seconds. Two traps building it: an AKLZ
  stream starts at +0x10 (fn_801C64DC's first read offset), not after the 0x20 bytes the
  loader reads for the header, and starting at +0x20 decodes `/ending/sr.mll` to zeros;
  and the battle characters' `/bchara/*.mld` files are not field models (their texture
  table word reads 0xED000000), so the model converter stops on them. (That is the
  check's harness: in a run on 2026-11-15 `fn_801DB244`, the field's own loader, loaded
  and converted `/BCHARA/MB102.MLD`, and the model drew in the field; see the item
  below.)
- **An enemy's battle model loads and draws in the field.** `/BCHARA/MBnnn.MLD` is an
  ordinary model file: `fn_801DB244` loads it by path, registers its texture archive
  and relocates it, and its first record holds one chunk model (in the +0x14 list, an
  8-byte "NJCM" header before the object, which `fn_801C8930` skips) and its motions
  (the +0x1C list; MB102 has 28). Drawn from a task with the sky fish's calls
  (`fn_80299040`, push, `fn_80286EE8`, `fn_8028B498`, translate, rotate, scale,
  `fn_80292D88`, pop) at scale 1 it stands beside Vyse at its battle size. The first
  try stopped in `fn_8029D0F4` at address 0x19: it drew with the record's own texture
  list (+0x20), which has one entry for MB102, where the model's list (in its model
  reference, from the NJTL chunk) has the 13 its polygons index. Loaded this way the
  model costs its unpacked size (316,384 bytes against 314,956): the model part and
  motions stay in the main heap (97,824) and the texture images go to heap 1 (217,216).

- **Format recognisers by header shape collide.** The .std record-table test (halfwords
  0, 1) also matched every model file with one record (an s32 count of 1), so Vyse's
  battle model (`/BCHARA/MA000.MLD`) was converted as a table and the battle intro
  stopped loading. The recogniser now rejects blocks that carry a model file's records
  offset, checked against all 221 tables and 537 one-record models on the disc. Check a
  recogniser against every file on the disc before trusting it.
- **The disc has oddities retail never notices.** One effect model's NJTL name NUL
  overwrites its "POF0" tag (E1800101.MLD in /BEFF/PCWIN.MLK, "\0OF0", one in 67,723;
  the game's relocation code never reads the tag, and the converter stopped the battle
  on it); some `/BEFF` archives have little-endian headers or entries. Converters check
  what the game's code checks, not what the format should be.
- **Round-trip a format over the bytes the game reads, not the whole file.** The
  battle command tables (`.std`) start each payload 8-aligned, and the 4-byte pads after
  payloads whose size ends in 4 hold leftovers of the tool that wrote the disc: 13,932
  pads, non-zero in 157 of the 158 distinct tables; two tables also carry 48 bytes past
  the size their header declares. A whole-file rebuild therefore "failed" on 157 tables
  when every field was right. The loaders copy `size` bytes from each payload's offset
  (`battle_command_allocate_payload`), so nothing reads the pads; the round trip in
  `tools/effects/effects.py` (`read_mask`, `same_reads`) compares the header, the entries
  and the payloads, and lists the rest. Found by its survey over the extracted disc,
  2026-11-18.
- **A zero word in the files you looked at can be the tail of a string.** The packed
  archive's directory records were read as `char name[0x10]; u32 0`, which held for
  the world map's encounter containers; in the .mll archives names of 16 to 19
  characters run on into that word, so swapping it would garble them. Take field
  widths from the readers' structs (fn_801E48A8 declares `name[0x14]`) and check them
  against every file of the format.

- **List every disc container format once and check each has a converter.** A model-file
  audit (PR #29) found the status, discovery and shop screens' resources unconverted:
  nothing converted the directories of the disc's 11 .mll archives, big-endian
  containers of the format battle_data.c already converts for encounter files. Each
  directory is now converted once on load; a sanitizer-checked harness covers all 11
  archives and their 96 files.
- **An in-place converter must convert each byte exactly once, unused entries
  included.** MusyX bank conversion walked a missing keymap chain and left fields
  big-endian (commits d6d4708, 3e84400): a shared 0xFFFF end marker reached by two paths
  was swapped twice (back), songs without sections end their header early, and pattern
  tables list patterns no track plays. Keep a visited set; the converter logs each bank.
- **Turning a rotation back into the game's Euler angles needs the gimbal-locked case
  and the previous angles.** The model round trip (tools/models, 2026-11-18) passed
  1,290 of 1,291 battle files and failed on Vyse (`player.mld`): node 31 of
  objPlayerAct sits at angles (-7735, -49152, 7735): Y a quarter turn, where only X - Z
  is fixed. The textbook decomposition took atan2(0, 0) for both and wrote
  (0, 16384, 0), turning that joint by 85°. `angles_of` now keeps one angle from the nearest known angles (the
  node's own, or the previous frame's) when the middle axis is locked, and picks the
  solution and turn nearest them otherwise, which also keeps a motion's keys from
  jumping between equivalent angle sets.
- **Model files repeat texture names with other pixels, and set clamp and mirror
  together.** jouchu.mlk's members hold two textures named e2100002 (and four more
  pairs); a lookup by name finds the first, so pair textures by place. Battle stage
  texture chunks carry both 0x2000 (clamp S) and 0x8000 (mirror S); clamp wins
  (material_bind_list_texture), so compare and rewrite the wrap a word means, not its
  bits.
- **A motion's missing tracks are part of it: write back only the channels it has.**
  The field round trip failed on every fish (`fldFish2`, 30 files): the record holds
  two trees with different rest poses, and its motions key only a few nodes (motion 0:
  node 2's position and nine nodes' angles), so every other node keeps the rest pose
  of the tree playing it. The importer padded each unkeyed node with a constant key
  taken from the rest pose of the tree whose animation it read (tree 1), which moved
  tree 0's node 3 from (-0.235, -0.024, -1.243) to (0, 0.208, -0.622). Found by the
  Mac round trip; the debug dump of both trees' nodes and both motions' tracks showed
  the constants were tree 1's. Export now writes a channel per track the motion has,
  import writes only those, and a motion that fits two trees is written once.
- **A modded file must keep its textures' size: the texture memory is the retail
  size, and when it fills the field crashes later, somewhere else.** The first
  `--files` test (2026-11-18) tinted all 158 textures of Pirate Isle's village
  (`field/a002a.mld`) and the game crashed entering it: SIGSEGV reading 0x54 in
  fn_80227810_load_entry (texture_cache_register_list, from an object's texture list in
  platform_actor_task), with no FATAL. The importer had stored every changed image as
  RGBA8 (16.5 MB where the disc's CMPR took 2.8); texture 151 of 170 (`tt02a112`)
  failed in render_texture_build_new_record (no memory, error 6),
  texture_cache_register_archive_texture returned 0, and its callers take 0 for the
  archive's end, so the last 20 textures were never cached and the first object that
  named one read a missing image. Found with temporary logs in the Mac session; a mod
  tinting only the cheapest textures under a 4 MB budget loaded. Fix: the importer now
  writes a changed texture in its disc format at its disc size (new encoders in
  `gx_texture.py`; over the disc's 111,946 textures re-encoding gives the same length
  every time, CMPR within 2.6 of its decode), and the port logs the texture that did
  not fit (`skies::textures`).
- **Read a blend factor by its slot: 2 and 3 are the other side's colour.** The export
  of Pirate Isle's village showed an opaque white box around ten potted plants
  (`wall_13`…`wall_22`) that neither Dolphin nor the port draws. Not the parameters
  (the `draw` word's low byte was 0), not a hidden node (flags 5), not a second model:
  node 1 of each plant's tree is an untextured 8-vertex box whose material word 0x1013
  blends (2, 0). In the source slot GX factor 2 is the destination's colour, so the box
  draws `box x framebuffer`, a multiply by white, which changes nothing. The exporter's
  factor names came from the destination slot ("src_colour") and it exported the box
  as an ordinary material; the other plants' boxes (`wall_0`…`wall_11`) only hid
  because their diffuse alpha is 0 and the exporter masks below 0.5. Found from a dump
  of every wall record's parameters, nodes and materials on the Mac. The disc has 1,256
  such multiplied boxes (and 146 specks), also inside townspeople and creatures in grey
  178; exporting the grey ones as a darkening put dark boxes round every NPC, so every
  untextured multiply now exports clear, and extras name each slot's factors.
- **Take a scale from where the game last sets it, not where it is first set; and a
  round trip through the same reader cannot see a wrong scale.** Every vertex the
  battle characters share between two joints (95 on Vyse's ma000, 85 on Aika's ma001,
  63 on the Valuan Soldier's MB000) exported at the model's origin and stretched into
  long blades when posed. The weighted chunks (0x2C) carry 8-bit shares that add to 255
  (127 + 128, 26 + 230), and the game draws them with lbl_80347ED8 = 1/255, which boot
  sets (chunk_cpu_set_word_7ed8, boot.c); the tools had taken setup.c's earlier 1/65535
  (lbl_8034D29C), so each vertex landed 1/257 of the way out. The whole-disc round trip
  passed all the same, because it compared both files through that one reader, and the
  importer wrote shares of 65535 to match, which the game would have drawn 257 times too
  far out. Found by skinning every vertex of the three models numerically on the Mac
  (no vertex with one joint was at the origin; every shared one was). Both now use 255,
  and a unit test checks a shared vertex lands away from the origin.
- **Within a model file, pair things by place, never by name; and one motion can
  serve trees of different sizes.** Writing shape motions (NSSM) back failed on 29
  field files and gave wrong vertices in a 30th in the first disc round trip of the 512
  files that have them. Record names repeat within a file (27 of the 29 were `sb_wing`
  records), so meshes named `<record>.<k>.node<i>` repeat too; the importer paired an
  edited mesh with the fresh export's by name and took another record's morph targets
  (a KeyError on a value array it had never read). It now pairs meshes through the
  animation's own nodes, whose names are unique within one record's tree. The 30th,
  Pirate Isle's a109d `promi`, plays one shape motion on 12 trees whose morphed node
  holds 4 to 32 vertices; each tree reads as many values from the same arrays as it
  has vertices, so rewriting the arrays at one tree's count left the larger trees
  reading past them. Arrays now keep the disc's values past the edited tree's count.
  Also from that run: a008aa's `wallmot` keys normals for a node that has none (the
  game never reads them), and a mesh carrying 29 shape motions' targets made one edit
  rewrite all 29 (the change check now looks only at the motion's own targets). Found
  by the Mac round trip (`models.py roundtrip` with its `--log`) and a fit survey of
  every NSSM on the disc (1,580, all type 0x30; 61 of the 64 that fit no tree have no
  keys at all).

## Retail bugs

- **A battle's script can pick rules the file doesn't have; read what retail reads there
  before deciding what the port does.** Route 520's script (session 34) picks turn
  row 2 of r520a.tec, which has two rows (164 bytes), and ship_ai_evaluate_rule indexes
  `rules[row][round]` with no bound. The port played none in the turn's third round,
  Dolphin cannon unit 0. A Dolphin run with 32-byte watches on `[0x80347048] + 0xA0`,
  `+ 0xC0` and `+ 0xE0` showed what retail reads: zero padding to the 32-byte aligned
  length, then the next arena block's header (two links and its size, 0x820). Read as
  a rule, the size word is "party hull at most 2080%", which always passes. The port
  now gives the buffer those bytes after the file and logs the row
  (docs/game/ship-battles.md, "Turn rows past the end of the file"). How it was found:
  the port's and Dolphin's enemy cards differed in one round of one turn, the turn row
  watch said 2, and the rule decoder (`build/shipsweep/tec.py`) said the file had rows
  0 and 1.

- **The US translation outgrew some of the Japanese game's text buffers, so look for
  `strcpy` into small stack arrays.** At the Maramba guild office, choosing Wanted List
  and pressing A on a bounty aborted the port (Endymion's pad18 and pad19, 2026-10-11).
  It stopped in `__stack_chk_fail` from fn_801B7274, called from fn_801BCAF4 for bounty
  0, because the stack protector's canary was overwritten. fn_801B7274, which draws
  the poster's header, copies the bounty's name into a 0x14-byte buffer, and "Baltor the Black Bearded" is 25 bytes with
  its terminator. Rupee of the Larso Clan, Vyse the Fallen Pirate and Daikokuya the
  Wealthy also overflow it. On the console the overrun lands in the rest of the frame
  harmlessly. An lldb read of lbl_802EBF7C gave the names and lengths; the sibling
  copies (fn_801B6E5C, fn_801B737C) already use 0x20-byte buffers. The override gives
  fn_801B7274 0x20 bytes too, and the replay then shows Baltor's poster. Dolphin
  didn't follow pad19 (it opened a save menu early), so the screen hasn't been
  compared.
- **Retail reads freed or unterminated memory and gets away with it.** Killed tasks
  leave children pointing at the freed parent (the battle intro; the scheduler now
  detaches them, each keeping the flag it would have inherited); the battle grid asks
  whether a piece moves twice before building its path, and walks an all-zero path with
  no end marker (the walk stops at the piece's end, retail's answer); the battle
  teardown fn_8000A3FC frees an entry, then frees a slot handle read from it, a no-op on
  retail (skipped, PR #17); fn_801CBE38 read a finished request's link after freeing it
  (commit 7013c62, caught by the ASan heap red zones of f064f78). ASan catches all of
  them. Fix by giving retail's answer without the read (detach, bound, skip), and cite
  the porting rules entry.
- **Some are real library bugs.** MusyX 1.5.4's group-kill walk reads the next link
  after seqStop has moved the instance to the free list, so it stops only the first
  sequence; a fading one then played from a freed song bank.

- **Find who freed memory ASan names by logging frees, then `bt` the free in a release
  run.** ASan stopped at the teardown after the crystal vision (~30954) in fn_801E85BC:
  a texture-scroll slot of lbl_803474EC still pointed into a028ea07.mld, which a script
  command had unloaded at 30937 (fn_80109A94 -> fn_80109B8C). Retail writes into the
  freed file harmlessly; fn_80109B8C now frees and detaches such slots first:
  [docs/lessons/texture-scroll-slot-after-free.md](lessons/texture-scroll-slot-after-free.md).
- **When a fix guards one free path, find every path that frees the same kind of
  object.** The fix above detached texture-scroll slots only in fn_80109B8C, which frees
  field data files. Route files (a scene's scripted movement data) are freed by
  fn_800DE9BC and fn_800DF5C0 instead, and a slot could still point into one. Leaving
  an area (Endymion's pad22, 2026-10-19, frame 79533), the field teardown reset such a slot (fn_801DDCA8 -> fn_801E8580 -> fn_801E85BC) into
  memory a route file freed at 74049 had held. The port had handed that memory out
  again, so the reset read garbage strips (block count 9999, step 0x80000001) and wrote
  two bytes at a time across the next file's header and heap cells. A key lookup then
  read the zeroed header (fn_80109468, address 4), and with that guarded the allocator
  crashed on a smashed cell. lldb found it in three runs: a Python callback on every
  file registration and free (fn_801096FC, fn_80109118, fn_801E17E0 conditioned on the
  file) to rule out a stale registry node, then a watchpoint on the last registered
  file's header, which stopped in fn_801E85BC. Both route paths call fn_80109118 just
  before the free, so it now detaches the slots (`src/game/include/uv_slots.h`, shared with
  fn_80109B8C), and the replay runs on into the next area.
- **A port fix that detaches an object from retail's freed memory must also stop its
  other users, or they take a path retail never takes.** Endymion's session 25 crashed
  at frame 67356, in the "definitely on an island" scene on the Deserted Island
  clifftop, in fn_8029D0F4 reading address 0xC: the texture list being drawn had a name
  record with no texture bound. The detach above had set the slot's coordinate table to
  0 when the model file of an animated beach prop (textures tt17f201 and tt17a221) was
  freed at frame 65842, as Vyse left the beach, and loaded again for the clifftop. A stale route object still drew the old slot. With a
  coordinate table, fn_801DE5F8 maps every frame through the slot's grid points to the
  list's one texture. Without one it took frame N as list entry N, so at frame 1 it read
  past the one-entry list, into the name string after it ("tt17f201", then a zero
  binding word). Retail keeps the table and draws whatever the freed block holds, mapped
  to the first texture. The fix: the detach also clears the slot's model, and both draws
  (fn_801DE5F8, fn_801DE504) skip a slot without one. That model was in the freed file
  anyway. Found in four replays of the recording: the crash report and an lldb attach
  gave the null binding at list index 0x4000 & 0x1FFF. A log in fn_801DE5F8 showed the
  one-entry list against the slot's 16 frames. A log of each list change per slot, and
  of each detach, showed the slot detached at 65842 and drawn at 67356. Attach lldb
  late (`process attach` once the log reaches a marker frame): a launch under lldb ran
  this replay several times slower.
- **Read an ASan write's offset into the poisoned span before trusting the line's
  text, and check whether the function was handed the thing it frees.** The s35-sail
  ASan run stopped at 9246 in fn_8015DC8C, read at first as the morph state's flags
  write. The game heap poisons from the cell, so span + 0x214 is a 0x270 actor's +0x1D4
  (0x40 of headers): the store after the target's free. The discovery task
  (fn_8020DD1C) passes fn_8015F180(actor), which is the morph target itself, so the
  finish frees its own object and then writes into it, as retail does. The store now
  comes first:
  [docs/lessons/morph-target-write-after-free.md](lessons/morph-target-write-after-free.md).
- **A callee that copies a whole record overruns a caller's shorter local.** The ASan
  run stopped on the world map (~34500): fn_802256A0 copies its 0x34-byte ground-query
  state into the candidate on a hit, and fn_80115A4C's local `second_candidate` (and
  fn_80114950's `candidate`) declare only the 0x32 bytes up to +0x30. On the console the
  last halfword lands in the next stack word. ASan names the frame and the local (a
  52-byte memcpy into `[32, 82) 'second_candidate'` of fn_80115A4C's frame); declare the
  local at the callee's full size. Earlier, the port's ground-query result blocks were 4
  bytes smaller than what fn_8022445C writes: size a buffer from what its writer stores,
  not from what its readers use.
- **A variadic call that leaves out an argument reads a register on the console.**
  fn_800C24CC formats the world map's path as "%sa%03da.ect" with only the `%s`
  argument; retail's r6 held the route 0x63 (a099a.ect), the host read garbage, and the
  world map crashed at 34520 reading 0x79C. Pass the value retail's register held:
  [docs/lessons/retail-format-missing-argument.md](lessons/retail-format-missing-argument.md).

- **A stack record a callee fills can be larger than the caller's declaration.** The
  save menu's first ASan run stopped as the menu opened (frame ~25775 on
  `opening-antonio-save.txt`) with a stack-buffer-overflow at fn_801CAD3C.c:31:
  fn_801C5398 declares its render-state record as 0x24 bytes and fn_801CAD3C fills 0x28
  (its last store, +0x24 = 0). Release runs and the console never notice (retail's frame
  has room there). The override declares the 0x28 bytes; about 120 other units
  pass their own records to fn_801CAD14/fn_801CAD3C and were not checked.

- **A use-after-free whose stale bytes happen to be harmless: confirm it is retail's
  with a trace, then define it.** After Antonio's battle (PR #45) the pose cache in
  fn_800A0028 tests a resource's flags after the field freed it during the battle;
  Dolphin happens to read 0 there, and ASan reported use-after-poison. The port skips
  the test while the resource has no users, which re-resolves the cache anyway
.
- **Matching retail's arithmetic can wake retail bugs that wrong arithmetic hid.** Once
  decision 0013's floating-point fix was in, the opening's route builder overran its
  path: retail writes one keyframe past it, which never happened while segment lengths
  came out zero. The path gets a spare slot.
- **ASan finds retail overruns the console survives; define them, don't reproduce
  them.** The banner text's centring overran its buffer (the "va" crash, PR #28); the
  override bounds it, as porting rules asks.

## Audio

- **Running the game faster while the sound keeps real time changes the game's state
  wherever the game waits on a sound, so a fast-forward must be recorded with the session.**
  Fast-forward (docs/fast-forward.md) was meant to leave every tick as it was. Replaying
  s35 with `SKIES_FAST_FORWARD=4@12114-14000` parted from the 1x trace at frame 12700 in the
  deck boss's opening exchange (and s35-sail's at 16737, leaving its random battle). The
  cause: a "STREAM SET" battle command (battle_command_stream_set_task) starts a voice
  stream and holds the battle's script, polling sound_handle_is_playing every tick, until
  it ends. The voice lasts one second of sound: 30 ticks at 1x, 123 at 4x (started 12618,
  ended 12648 against 12741), so pad35's A press at 12696 reached a script still waiting
  and was dropped. Found with the function trace build tracing sound_handle_is_playing
  over 12560 to 12760, the only sound wait polled there. The fix is not to make the ticks
  equal (the voice would have to be cut or sped up) but to replay what was played:
  `--record-pad` writes `# fast-forward FRAME SPEED` lines and `--replay-pad` applies them,
  and a 4x run recorded that way replayed byte-identically over 17,000 frames.
- **Under `--pace`, real time must follow the virtual clock wherever it moves, not only at
  frame ends.** Endymion heard the battle music pause during the transition into a battle
  and pick up again (session 37, 2026-11-17). Retail doesn't: Dolphin's DSP dump and the
  port's game-time dump both run straight through. The battle transition reads four
  `/battle/` files inside one frame, and the disc waits moved the virtual clock 611 ms on
  in 42 ms of host time (frame 1436); the AI buffers for it came at once, the output kept
  250 ms and dropped 355 ms, then `--pace` slept 592 ms at the frame's end with nothing
  made, and the card starved for 334 ms. Found with the new `SKIES_PACE_TRACE` ("ahead
  590.9 ms frame end", no "behind" lines, so not a host stall) and a temporary drop/gap
  log in `output_play`. `pace_hold` now sleeps inside the frame once the clock is two
  fields ahead: no drops or starvation in the whole replay, pos/seeds/DVD traces
  byte-identical. A game-time `--dump-audio` can't show this kind of gap.
  [lessons/paced-load-music-gap.md](lessons/paced-load-music-gap.md)

- **Take a loop's start from the sequencer, not from how the audio sounds.** Endymion
  heard the world map's Dreamcast music "starting over too early" (2026-10-19). dcaudio
  found each loop's length from the envelope's self-correlation, which was right, and
  its start as the first second whose envelope matched one loop later. In M0231 and
  M0232 the intro sounds enough like the loop to pass, so the start came out at 1.7 s
  and 15.4 s. render.c's log of the driver's read position (word 7 of port 0's status
  block) shows the position at t and t + 140.521 s agreeing only from 40.6 s in M0232
  (7.0 s in M0231): before that, 0 to 16 percent of each second agreed, and after it 98
  to 100 percent. So each pass jumped back 25 s (and 5 s) into the intro. The start now
  comes from the log; M0233's (6.6 s) was already right. Re-rendering every song moved
  49 of the looping songs' starts later: most by under a second, but 20 by 3 s or more,
  up to 64 s (M0328, 0.03 s to 63.9 s; M0316, M0256, M0372 and M0282 by 29 to 48 s).
  A later start is always safe, since the position repeats from there; an early one
  replays part of the intro on every pass. Envelope correlation of the
  audio itself was no help here: the AICA's free-running LFOs keep two passes at 0.4 to
  0.8.
- **A loop the driver waits out is not part of the loop; cut the recording where the
  wait starts.** The boss battle's "opportunity" music (M0460 song 6, the low-health
  version, with the Dreamcast music) played 20 to 30 s, stopped for a few seconds and
  started over (Endymion, session 30, 2026-11-09). render.c's log of the driver's read
  position shows the Dreamcast sequence jumping back to its loop point every 13.25 s and
  standing there, silent, for 3.5 s before the next pass, where the first pass went
  straight on. dcaudio's envelope loop (find_loop) had taken two passes with their gaps
  as the loop, so the recording's gap played every time round. `loop_wait` now ends the
  loop at the first stretch of 1 s or more where the position stands still at the
  position the first pass held at the loop's start, silent from 1 s in; a rest written
  in the music (M0376 song 0 waits 2 s at its loop on the first pass too) is kept. The
  log notes the next pass about a block late, so the silence test stops 0.25 s before
  it: the first try missed song 6's first stall by 20 samples. Songs 6 and 7 are now
  584,256 frames (13.25 s) with the loop from frame 448; a sound-test dump of song 6
  plays through without a gap.
- **Find a song's layers from its data, not from one song.** The Dreamcast stem tool
  cut layers for MIDI channels 12 to 15 because that is where M0231, the first
  world-map song checked, starts its layers silent. M0233 starts 10 and 11 silent too
  (setup events `BA 07 00`, `BB 07 00`), and the game raises them (fn_8009CBBC sets
  tracks 10 to 15), so with the Dreamcast music those two parts never played. Endymion
  had heard an instrument missing in Lower Valua (2026-10-10), and because the field
  scripts me034 and me035 also name M0233 we guessed it was the same bug. It wasn't:
  Lower Valua plays M0237 (Endymion, 2026-10-12), which starts no track silent, and the
  instrument is there, only quiet in the Dreamcast mix. Check which song an area plays
  in a run before tying a report to a song from its scripts. A
  scan of every Dreamcast `M0*.MLT` setup block for a channel volume of 0 or 1 found
  only M0231, M0232 and M0233. `LAYER_CHANNELS` is now 10 to 15, and a channel counts
  as a layer only when its sequence starts it silent.

- **The silent DSP must still move voices.** MusyX learns how far a voice has played
  only from the position the DSP writes back into its parameter block. A DSP that
  outputs nothing must still advance positions (pitch, loop, end), or no stream ever
  ends and the game waits forever (the battle's victory voice; no stream, the title's
  included, had ever finished). A second bug sat under it: the .dsp stream headers were
  read in disc byte order, so every stream's sample rate was 0; they are converted as
  they load. The title stream then played its full ~129 s, refilling about once a
  second.
- **Completions must reach the game in the console's order, not just at its rate.**
  The port made exactly as many AI interrupts as Dolphin, but delivered a field's worth
  in one batch while the DSP resume each one queued waited behind them. MusyX did a
  sound frame for 61% of the interrupts, and the title stream refilled every 50 frames
  instead of 30. Count both ends of a handshake (here AI callbacks against salCtrlDsp
  calls) per field, not one side's rate. A host timer that returns its interval also
  runs slow: count periods against a schedule kept from the start (the real-time AI
  clock ran about a quarter slow that way).
- **A silent subsystem hides its upstream bugs; give it an output before trusting
  it.** With the DSP mixing, the title stream matched Dolphin at once, but after New
  Game the port linked no synth voices at all, then linked 59 that mixed at volume 0.
  Three bugs, all older than the mixer: (1) `hwSetPolyPhaseFilter` (fn_80283C2C) read
  the u16[4] table lbl_803469E8, declared as a u16 scalar, so the loader swapped only
  its first entry and coefSelect 1 read as 0x100 (`hwSetSRCType`, fn_80283C00, read
  lbl_803469E0 the same way; src/musyx/fn_80283C00.c fixes both) (top octave 6.7 dB low against
  Dolphin until fixed); (2) the selection units' `synthJobTable` was a common object
  of its own while the game's synthAddJob (fn_8026C48C) queues into lbl_8032BBDC, so
  event jobs queued from macros never ran, the voice's slot stayed marked busy and
  `hwStart` never came (found by watching voice 35's eventJob with lldb: queued at
  slot 0x11, slot 0x11's list empty); (3) `synthMasterFader` the same way: the game's
  faders (fn_8026CF58) set lbl_8032B59C while ZeroOffsetHandler's copy read 0. An
  audit of every unbound MusyX variable the selection units share found eleven more
  (aux callbacks, BPM table, vid lists, MIDI controller state). Bind each MusyX name to
  the retail label other units use (config/musyx_bindings.json), and when a unit
  includes a whole vendored source, check the state it shares, not just the functions.
- **Compare audio with Dolphin sample for sample, not by resampling.** Dolphin's DSP
  dump says 32028 Hz, the port's 32000 Hz, but both are the same samples, 160 per
  sound frame; resampling one to the other's rate smeared the comparison (correlation
  near 0, a false 4 dB loss at 8 kHz). Compared index for index the title stream
  agreed to 3 LSB. `tools/audio/compare.py` does this.
- **A decompiled source's name is a guess; check what a function's numbers mean.**
  fn_8007D42C is described as a "party recovery advisor" (inventory items, prices),
  but its "items" are the battle's enemy members 4 to 11, its "prices" their max HP,
  and its "menu" requests are fn_802182F4 music lists: it is the battle-music mood
  task. It was found by listing every caller of fn_80218570/fn_802182F4 in the decomp
  after the music handle trace (`SKIES_SOUND_TRACE`) showed no change in ordinary
  battles at low HP.
- **Correlate a dump against what else could be playing.** Every GameCube sound-test
  dump turned out to hold the title stream underneath (FFT cross-correlation with
  `m02`: 0.15 to 0.48 per 10 s window, at the same lag in every dump; at most 0.06 for
  an unrelated recording). Listening on a phone caught it first; the correlation said
  where it came from.
- **Host code that writes a time the game reads must use the game's clock.** The
  sound test kept the title screen from restarting its stream by setting its tick
  (lbl_80347844) every frame, but platform code is not under the prelude's rename, so
  `OSGetTick` there was aurora's host clock while the game's units read
  `skies_os_get_tick`, the virtual clock under `--fast`. The title's elapsed time came
  out as anything, and it restarted the title music under every dump. Found by logging
  the tick, the title's own elapsed (lbl_80347840) and the stream handle each frame:
  the elapsed read 26834 ms one frame after the tick was set. Call
  `skies_os_get_tick`/`skies_os_get_time` from host code.
- **Read what a handle is before naming what it controls.** fn_8009C518 is called the
  field ambience task, and its handle comes from fn_80218DC4, described as a "protected
  stream handle when sound slot 2 is current". That read as a separate ambience sound,
  until its body showed it returns lbl_803477E0, the background music, when the current
  track (lbl_803477DC) is 2, the m02xx field songs: on the world map the game fades
  M0231's own tracks 10 to 17. One line of the callee settled what a page of notes left
  open.
- **Measure a control's curve on both machines before mapping one to the other.** The
  world map raises M0231's layers with sndSeqSetMidiCtrl14(controller 7, 0 to 127),
  which by MusyX's source puts the level in the 14-bit volume's low byte and should be
  near silent; pushing tracks 10 to 17 through the same call from the sound test
  showed the layers clearly audible at 127 and unchanged at 127 x 128, and a gain
  following (level/127)^2. The Dreamcast driver, with the level patched into the
  sequence, follows the same curve, so the stems take that law. The test also showed
  which tracks exist: 12 to 15 change the mix, 16 and 17 nothing.
- **To tell what a lossy file was made from, predict each codec's noise from its own
  steps.** Neither version of a sample is the master, so a difference between the two
  says nothing about which is closer to it. An ADPCM decoder knows its step at every
  sample, though, and the error that step implies (AICA levels step/4 apart, DSP-ADPCM
  2^scale). Effect samples differed by 0.81 of the GameCube codec's predicted noise
  alone, so they were encoded from the Dreamcast's decode. Voice streams differed by
  1.4 times both codecs' noise, so they were encoded separately (docs/audio.md "Sound
  effects"). A first Python decoder wandered off by thousands for loud, noisy samples
  because it didn't cap step × 15/8 at 0x7FFF before adding, as yam.c does. Once it
  did, every sample tracked the GameCube's copy.
- **A failed match can be a changed rate.** The `cr` banks' samples matched nothing on
  the Dreamcast by length and sample-by-sample correlation. Each had the same
  *duration* as a Dreamcast sample, at half the rate. Search by duration, resample,
  then correlate.
- **The title screen leaves after its stream's length.** It times itself from
  lbl_80347844 and goes to the opening demo after 0x1686B ms (92 s), so a sound test
  that holds the title must keep that tick current (src/devtools/sound_test.c).

## Host runtime and aurora

- **A new install has no shader pipelines: judge pop-in on a second run, and ship a starter
  cache.** The first run on the Odin 3 Portal (2026-12-09) drew the intro with "a lot of stuff
  pop[ping] into existence". Cause: aurora skips a draw whose pipeline is still compiling
  (`PipelinePriority::Normal`, "async skip draw"), and the install's `pipeline_cache.db` and
  `dawn_cache.db` (the app's private files) were empty; the Mac's cache has held thousands of
  configs for months, so it never shows there. Found by recording the attract intro with
  `screenrecord` after deleting both caches (`run-as ... rm -f files/pipeline_cache.db*`), then
  with them filled, and diffing the two at each matching cut: filled runs differ by 0.2 to 0.4
  grey levels in mean, the emptied one drew the fortress searchlights (81.5 s) about 15 frames
  late. Fix: `tools/android/pipeline_seed.py` packages the Mac's configs as aurora's
  `initial_pipeline_cache.db` in the APK's assets (docs/android.md); the device compiled all
  4,460 in about a minute behind the launcher, and the fresh install's intro matched the warm
  one at every cut but for a frame or two of timing. Also: the Odin 3's logcat ring is 256 KB
  and permissive SELinux floods it with avc lines, so the port's info lines are gone within
  seconds; `adb logcat -G 16M` before a run.
- **What one layout leaves unused in a launch isn't stale: aurora's cache prune had the launcher
  delete the game's compiled shaders.** With cel shading on, the Odin 3 Portal compiled its
  4,580 pipelines again after every Set Sail (Endymion, 2026-12-10), though Dawn's compiled
  blobs are kept in `dawn_cache.db` and a warm launcher loaded its own in 4 s. Cause: the
  launcher and the game are one process with two render target layouts. Cel shading asks for
  the normal buffer, a second colour attachment, so aurora rebuilds every pipeline for it once
  the game draws; but `cache_prune` ran when the queue first emptied, in the launcher, and
  deleted every blob the launch hadn't used yet, the game's. Found from the file alone, copied
  off the device with `adb exec-out run-as <app> cat files/dawn_cache.db`: 40.2 MB after the
  launcher, 70.5 MB with the game running, and the same 4,256 rows as before at the next
  launch, with row ids up to 15,901. Not seen on the Mac, where Metal keeps a shader cache of
  its own. Fix (aurora `gpu_cache.cpp`): each entry's last launch is recorded every time the
  queue empties, and an entry goes after 30 launches without a use; `gpu_cache_tests` plays
  the launcher-then-game launch. On the device the count after Set Sail went from about
  75 s to about 4 s, with the same 9,368 rows before and after, across an `install -r` too. An `adb install -r` was blamed at first; check a second
  launch of the same install before blaming the update.
- **The 2D frame's eye space is centred with y up: turn a screen point through the
  projection before using it in eye space.** On 2026-12-07 the live battle's status boxes
  were to shrink to half size towards their top-left corner, measured from a capture as
  (22, 114) in 640x480 screen units. The first build scaled each vertex's eye-space x and y
  about (22, 114) taken as eye coordinates, and the strip landed 160 pixels right of where
  it should, though at the right height by luck. The 2D projection maps eye x -320..320 and
  eye y 240..-240 (up) to the screen, so (22, 114) in eye space is the screen's (342, 126).
  The fit was checked from the capture: the half-size strip's left edge, 182 in screen
  units, is the full-size edge (screen 22) moved halfway towards 342. `skies_widescreen_pin_scale` now takes a screen
  point and turns it through the loaded projection's x and y rows (the 2D table in
  docs/widescreen.md "Edge pinning: who draws what" already says y points up).

- **A draw added after a model's walk must run under the same layer as the draw it
  copies: the effect strip drawers pick the cull mode by the layer, and pass 4 draws two.**
  On 2026-12-07 the boot intro's ARCADIA was partly hidden by the cloud sea. The game draws
  the letters translucent with depth writes off: the muted flag 0x4000 of
  `scene_render_layered_pass` sets depth updates off, and the cloud planes sort after the
  letters. So the Eternal cards were walked a second time, into depth only, from
  `skies_intro_logo_drawn`. The pictures did not change by one pixel, even with colour on and
  the depth compare ALWAYS. Two experiments settled it. Setting `GXSetZMode(1, LEQUAL, 1)` before
  the game's own walk made ARCADIA opaque, so the planes do test depth. A plain second
  walk changed nothing at layer 4 and 24,982 pixels at layer 3. Pass 4 of
  `chunk_cpu_draw_model_effect` walks layer 3 and then layer 4, and the strip drawers set
  each strip's cull mode from `lbl_80300898`/`lbl_803008C0` by the layer, so a card's
  faces drew only in layer 3. The hook ran with the walker left on layer 4. Walking every layer the
  pass drew, with the alpha test at 230 gating the depth write, made ARCADIA opaque with
  no halo boxes (a z mode left on for the whole card wrote depth over its soft glow and
  cut the mist in rectangles). Also: a debug log showed the cards' strip word without
  bit 8 (translucent), because the intro forces strip flags through `lbl_80347EEC` 0x800
  (`(word & lbl_80347EE8) | lbl_80347EE4`). Read a strip's flags as the walker does.
- **A pass that draws over the sky must find the sky from how the game draws it, and set
  GX state on every draw.** `--real-clouds` and `--god-rays` (2026-11-05 to 11-12, landed
  2026-11-24): the sky is a few big models round the camera (told apart from a ship by
  their bounding sphere), each frame starts with a 2D quad that writes depth just short
  of the far plane, the field replays recorded lists so a depth range set on a change
  carries into scenery, and a 2D switch is not the end of the 3D scene (the Dark Rift's
  frames start with that quad and never switch back). The cases, with their frames and
  traces, are in [docs/lessons/god-rays-and-real-clouds.md](lessons/god-rays-and-real-clouds.md).
- **An edge pass must know which pixels are backdrop: a sky layer writes depth like
  scenery, and its own edges are not edges of anything.** On 2026-12-07 Endymion saw a
  near-black box in Crescent Isle's empty sky and cloud shapes traced along the horizon
  (`--cel-shade`, the walk to the cliff, ticks 2290 to 2959). The field draws its sky as
  stacked layer models round the camera; a layer that covers only part of the view and
  the alpha-tested cloud cards on the lowest one write depth, so the ink found a depth
  step against the clear depth at their borders, and the cloud cards' outlines shimmered
  frame to frame as the camera moved. Telling backdrops apart the way `--real-clouds`
  already did (a model whose bounding sphere holds the camera) and marking their draws
  in the normal buffer (aurora `GXSetBackdropHint`, normal alpha 2/3) took every line
  out of the sky in the five frames compared (2560 to 2950) while Vyse and the railing
  kept theirs (ink measured as the difference from a run with the outlines off). The
  marking has to be a FIFO command, not a host flag: the field replays recorded display
  lists after the code that drew them has returned.
- **A "the model holds the camera" test for sky must also ask for size: an interior is
  a model round the camera too.** On 2026-12-07 Endymion saw a port window with an
  upstairs room's walls and ceiling gone, a dusk sky and a sea of clouds in their place,
  the paintings and lamps floating in it. It was a survey run of session 31 with
  `--real-clouds --god-rays --day-night` (`SKIES_DAY_NIGHT=hold=dusk`) and `--cel-shade`,
  aboard the Delphinus. A replay to the bridge (ticks 42100, 42550, 43300) showed the
  walls and even the floor gone, Vyse running on the clouds. The bridge is built of
  pieces of radius 46 to 256 that the camera stands inside, centre within a fifth to a
  half of the radius, so `skies_real_clouds_sky_model` took them for backdrops: their
  draws went to the far plane, where the clouds take every pixel, and the ink's backdrop
  hint left them without outlines. A log of every model that held the camera
  (`SKIES_REAL_CLOUDS_SKY_LOG`, sessions 30 and 31 replayed whole, Crescent Isle, the
  world map at Yafutoma) found every true sky at 1,312 units or more (the title's 1,312
  to 2,499, Crescent Isle's 3,171 to 7,908, the world map's 3,332 to 39,884) and every
  other model at 256 or less; small ones (13 to 256) had passed the test in Valua and
  aboard. A backdrop now also needs a radius of 1,000.
- **A 60 fps replay must not blend a flipbook's cell step, even within `texjump`.** The
  same clip's shore waves looked choppy. Measured on the in-between pictures
  (`SKIES_CAPTURE=pictures`, Vyse standing): the water changed only every 4 ticks, the
  same with the outlines off and on, and Dolphin's frames of the same spot changed on
  the same ticks, so the step is the game's. But the picture between two water cells
  matched neither (mean difference 15.7 and 12.8 from them, 9.4 between them):
  with `uvs=0` it matched the next cell exactly, so the replay blended an indexed
  texture coordinate array. The water's five arrays (S16, 8 fraction bits) move exactly
  0.25, a cell of four in one texture, and `texjump` lets through only moves larger than
  0.25, so the replay showed half of each cell for a picture every 4 ticks. The array
  path now treats a uniform move of at least half the coordinates' span as a cell step,
  as the stream path's `UvStepped` already did; the in-between picture then matches the
  next cell (mean difference 0.0).
- **On a tile-based GPU, measure vertex and per-draw cost before fragments: scissor every
  draw to one pixel and see what is left.** On the Odin 2 Portal (Adreno 740, 2026-11-23)
  a busy village took 18.75 ms of GPU a picture and still took 8.46 ms with every draw
  scissored to one pixel; 4:3 instead of 16:9 hardly changed anything. Adreno runs every
  draw's vertex work in a binning pass and again in each bin. Aurora's vertex fetch
  decoded GX's packed bytes a component at a time with guarded word loads and run-time
  alignment branches; reading each vertex's words once and realigning them (the vertex
  window, aurora `8b3dc00`) took the village to 13.26 ms with byte-identical pictures. The
  game's 3,085 draws of ten vertices (it invalidates the vertex cache before every
  primitive and gives each a texture coordinate array of its own) then merged to 443 with
  `--merge-draws`, 5.6 ms with cel shading, but merged draws change texture detail along
  shared edges (derivatives are taken across one draw's 2x2 quads), found by comparing
  flat, coordinate and derivative fragments; so that one is an option
  ([case](lessons/tiler-vertex-cost.md)).
- **A screen-space pass drawn over the scene must fade with the fog as the surface under
  it does, and the fog must come from the draw that wrote the pixel.** On 2026-11-24
  Endymion saw cel outlines on distant world-map islands pop in and out as the ship turned
  (Odin, `--fps 120`; the same on the Mac at `--fps 30`, so not the frame replay). The ink
  faded from 15% to 50% of the far plane (9000 to 30000 on the world map), but the fog
  (`GX_FOG_PERSP_EXP2`, 420 to 1280) had all but hidden the islands long before, so a
  few-pixel silhouette kept near-black lines that came and went. The game sets fog per draw,
  with far planes that change its curve, so the fog at the time of the pass is not the
  pixel's: aurora now writes the normal target's length as 1 - fog (aurora `caeb871`) and
  the ink scales by it ([case](lessons/ink-in-fog.md)).
- **A pass that replaces the game's sky must also replace what the game's fog fades toward.**
  On 2026-12-07 Endymion saw, in the landing page's world-map dusk clip (`--real-clouds
  --god-rays --day-night`, held at dusk, Yafutoma Airspace), the wall gate's architecture
  blink in and out before it showed, and the god rays shine over it until it was fully
  drawn. Frames from the clip (ticks 2400 to 2560) showed why: the wall came in as a flat
  terracotta shape. The game fogs it toward its fog colour, its own sky's (exp2, 420 to
  1,280), and culls its pieces at a far plane of 1,200, where a piece is at most 93%
  fogged; against the game's sky that is invisible, against the real clouds a flat
  cut-out whose pieces came and went with the culling. The god rays took 60% of their
  shafts over all scenery past 270 units (`sky_near` 0.0015 of a 60,000 far plane, times
  3), so they lay over the cut-out until the wall came nearer and then stopped at once.
  The fix reads each pixel's fog from aurora's normal target (as the ink does): the real
  clouds march on past fogged scenery and move it from the fog colour toward those
  clouds by its fog (`fog_fill`), and the god rays count scenery as sky by its fog and
  take their share over it by its fog (`fog`). On the Mac, same inputs: the wall fogged
  into the clouds at 2420 and 2460, a faint ghost at 2500, out of the fog by 2540; 2700
  within 8 levels of before; both off, pixel-identical to before; god rays alone within 8
  levels in one 26 by 31 patch. The pass costs about 1.25 ms a picture more there.
- **Don't elect the scene's view by counting loads: a model drawn under a turned matrix can
  outnumber the scene. Ask which load came under the view itself.** On 2026-12-07 Endymion
  saw the god rays flicker in and out of existence about 5 s into the landing page's
  world-map dusk clip (session 23 replayed, `--god-rays --real-clouds --day-night`, held at
  dusk, ticks 21615 to 22399). Every picture from 21700 to 21850 (`SKIES_CAPTURE=pictures`)
  showed the sun's glow and shafts appear and vanish in one picture, 9 times from 21721 to
  21773, each changing the whole frame by 13.6 to 21.8 levels on average. `SKIES_GOD_RAYS_SUN_TRACE=1` put
  the cause in the sun's placement, not the shader: on those ticks the sun's view direction
  flipped sign in x and z, strength 0.94 to 1.00 one tick and 0 (behind the camera) the next.
  The light-0 loads came in copies: the scene's (13 to 26 a frame) and, as Ixa'taka's
  islands filled the frame, copies turned 180 degrees about up (rows negated in x and z, 1
  to 65 loads), and `update_sun` took the most frequent. The ship's track (`--trace-pos`,
  moving (0.50, -0.86) at 21720) heads where the scene's copy looks (forward (0.41, -0.91)),
  not the turned one's. The real clouds take their view from the same choice, so they were
  drawn from the turned view on those ticks too, and from 21773 to the clip's end (the
  clip's note that the sun stays out of frame on that heading was this bug). The scene's
  copy is the one loaded under the view's own rotation, the matrix stack's base
  (`matrix_stack_base`, which the stars already read): counting only those, every frame
  took it, the sun's spot ran smoothly and the strength changed by at most 0.058 a tick.
  The shafts' strength is also eased now (a fifteenth a frame), so a camera cut fades
  rather than pops. The Yafutoma gate and Crescent Isle stills stayed identical to the pixel.
- **A pack's replacement is not drawn on the texture's first bind: aurora loads it on a
  worker thread and draws the original until it is published. Code that draws a
  replacement differently from the original must ask whether it is loaded.** On
  2026-11-23, with the wide-art pack (`--textures build/texture-pack/widescreen-art`), the
  opening's emblem showed a light band from x 592 on its first frames, at 4:3 as well as
  16:9 and 21:9. The wide-art code (`skies_widescreen_art`) matched the emblem's retail
  texture by its name and remapped the quad's u onto the 1216-texel-wide image from the
  first frame, but for the first 3 to 6 frames aurora still bound the 1024x1024 original
  (the 4x wide image is a 4864x4096 PNG whose mip chain is built as it loads), so the
  original was drawn with the wide image's coordinates: the picture moved 192 texels left
  and the texture's unused white past texel 640 came onto the screen. A log line at each
  change between loading and loaded, and captures of every frame from 1462, put the band
  exactly on the frames before "loaded" (1463-1467 at 4:3 and 16:9). The first session
  had seen it at frame 1500 and gone by 1800, sampling every few hundred frames on a
  slower load, which made it look like a long state rather than a load. Fix: aurora's
  `replacement_loaded` (the cache holds the selected entry's image) gates the remap, and
  `prefetch_replacement` starts the wide images loading when the pack is indexed.
  `aurora::texture::has_replacement` only says a replacement is registered, not that it is
  there to draw.
- **A format code with no standard (ASTC in a DDS) is whatever the reader says: take it
  from the reader's source and test against it, not from memory.** compress.py's first
  version wrote astc8x8 DDS files with DXGI code 186; aurora's `resolve_dx10_format`
  (lib/gfx/dds_io.cpp) reads 186 as ASTC 12x12 and has 8x8 at 162, so every 8x8 texture
  would have drawn as garbage. The tool's own `info` and `compare` used the same wrong table
  and agreed with it. A benchmark that called aurora's `load_dds_file` caught it: a 512x512
  file came back as 40,112 of its 87,424 bytes. test_compress.py now reads the codes out of
  aurora's source.
- **Under `--fast`, a poll is a question unless it is asked again; only a spin may move
  the virtual clock, and never inside an interrupt handler.** The port moved the clock on
  every status poll that found a read in flight. The main loop asks twice a frame
  (`loader_cache_drive_status`, `disc_error_message_for_status`) and MusyX's stream
  callback asks from the AI interrupt every 5 ms, so each refill of a streamed song (two
  0x3140-byte reads, every 30 frames) stretched a tick to 3 to 13 fields: the once-a-second
  judder Endymion saw in session 44's staff roll (215 slow ticks between frames 299,500 and
  305,000, mostly 7 or 8 fields). Found by sampling his live game (idle, but asleep in
  `pace_hold` under `audio_stream_transfer_callback`), reproduced at the title screen's
  stream, traced with `SKIES_IDLE_TRACE`, and checked in Dolphin, which plays every one of
  those ticks in two fields. `--retail-disc-polls` (decision 0031) fixes it; it is opt-in,
  because it moves loads from the boot load on and every older recording would replay
  elsewhere. [lessons/stream-refill-judder.md](lessons/stream-refill-judder.md).
- **A function defined `void` whose callers use its result works only by luck; the trace
  build shows it.** Retail returns whatever r3 holds, and for some functions callers rely
  on that: MusyX's `hwTransAddr` (fn_80284208) is a lone `blr`, so it returns its argument,
  and `InsertSamples` stores the result as the sample bank's base. The decomp's copy is
  `void fn_80284208(void) {}`; the release build compiled it to a bare `ret`, so x0 still
  held the argument and the bank loaded right. In the function trace build (docs/coverage.md)
  the wrapper's own code used x0: a coverage-only run handed MusyX the wrapper's site record
  as the bank (hidden by `--mute`), and any `--trace-fn` or `--knock-out` run gave it 0x8 and
  crashed in a memmove under `sound_bank_complete_load` before frame 1. Found on the Mac
  2026-11-16 by reading the crash's stack down to the store in `s_data.c`; fixed by giving
  the function its real signature, after which the shop replay's state matched the
  unpatched build's. A libclang scan of the units-only build found about a dozen more
  functions defined `void` whose result a caller uses (MusyX tail calls such as
  `aramGetZeroBuffer`, `collision_push_scan`, `ship_sound_event_post`, ...); each needs
  its retail result worked out.
- **A function table hides its entries from the `void`-result check; read what the
  caller does with an entry's result.** `tools/port/voidresult.py` finds direct calls
  only. The enemy AI's picker table (`lbl_802DFC28`) and test table (`lbl_802DFB10`)
  are called through pointers declared to return `int`, and three entries were defined
  `void`: picker 0 `battle_ai_target_selector` (fn_8008A150) ends by tail-calling
  `battle_board_pick_last_candidate` and so returns its result, picker 22
  `battle_ai_pick_self_stub` (fn_80088F60) is a lone `blr` and returns its argument,
  the slot, and test 10 `battle_ai_all_party_beyond_45_entry` (fn_8008B5E0) tail-calls
  test 7. The arm64 build got them right by luck, x0 being both the first argument and
  the result, and a tail call leaving the callee's x0 in place; on x86-64 the argument
  is in rdi and the result in rax, so the target would have been garbage. Found
  2026-11-18 while mapping both tables for the Lua enemy scripts (decision 0023), whose
  converter has to say which entries are copies of which; fixed by giving all three
  their real results (7bf92cb). `--extract-scripts` now compares every entry of both
  tables with `config/script_api.json` before converting.

- **Before tuning a post-pass mask, draw the mask itself with a debug view.** The
  day-night stars were masked to "where nothing wrote depth" on the belief that the sky
  dome and the cloud layers write none. The first night capture showed no stars at all,
  and `stars.debug=1` showed why: the whole upper sky was blocked, and only a thin band
  at the horizon was at the far plane. Packing the depth into the colour
  (`stars.debug=2`) showed values constant along each row (0.99798 at the top, 0.99926 a
  quarter down). That is a flat horizontal sheet, the fldCloud2 layers, which do write
  depth. The fix was to rebuild each pixel's point from depth and accept level sheets
  above the camera. A second wrong turn followed: the brightness cut-off (absolute
  luma 0.16 to 0.26) also hid nearly every star, because night gaps between clouds read
  0.21 to 0.24. It now works relative to the fog colour (2026-11-15, design doc Step 3
  results, Stars).

- **At night on the world map, light 0 barely lights anything; the ambient does.**
  Moonlight was first written as a pull, tint and lift on light 0 alone. Over the rock
  field near the pale moon, frames with it on and off differed by 0.35 levels, and even
  tripling light 0 (`moon.lift=2`) moved the rock field by one. Adding a 15% ambient lift
  (`moon.glow`) made the ship about a tenth brighter, and lit hills near the red moon
  21 levels redder. Change the ambient (the tint) for anything meant to show at night
  (2026-11-15, design doc Step 3 results, Moonlight).

- **A texture bound in place of a pack image must be filtered like it: one level unless
  the pack has mips.** `--lip-sync` first bound its open-mouth art (512 pixels over a
  128-texel face) with its own mip chain and trilinear filtering, while aurora loads a
  pack PNG as one level when there are no `_mip` sidecars (texture_replacement.cpp). At
  a distance the open frame sampled a softer level than the closed one, so the eyes'
  edges changed by up to 24 levels on every toggle and seemed to flicker. Found on the Mac
  by diffing frames with and without the flag. The art is now one level and goes through
  the game's own LOD and filter setup in `fn_8029D0F4`, like the pack image: over 117
  deck and room frames the eye bands differ by 0.

- **Lettering drawn at about one texel a pixel wants its top level alone in the pack.**
  The 2026-11-24 lettering redraws looked crisp in their 100% crops and soft in game: the
  command ring's Attack and the status box's names were blurred, as though nothing had
  changed. The 2D trace (`--trace2d`) at frame 9050 of the opening session showed why:
  each redraw is a 4x texture drawn at about 3x (the commands' 80x24-texel UV rect onto
  about 240x72 pixels at 1920x1440), an LOD of about 0.4, and the pack is sampled with
  linear mip filtering, so 40% of every pixel came from mip 1, a 2x2 average. Building
  those 37 DDS files with their top level alone (`compress.py build --single-level
  <pack>/manifest.json`) made Attack as sharp as the crop. Anything sampled near 1:1 or
  larger gains nothing from mips and loses edge contrast to them; keep mips for textures
  seen small or at an angle (docs/texture-packs.md, A whole pack's lettering).

- **A 2D atlas new to a pack keeps the game's 1x filtering outside what was redrawn.** The
  2026-11-24 lettering run laid the field menu atlas's new labels into a bicubic upscale of
  the original. On the results screen (s35 replay, frame 12750, 1920x1440) each element
  panel lost a 6x6 game-pixel corner to a see-through hole, where the current pack shows a
  cream lip. The atlas had no transparency there and ASTC kept the alpha, so the texture
  was faithful; `--trace-2d` named the draw: the panel's ground is UV 978.9,103.9 to
  1004.5,111.1, a strip opaque from u 980 and v 105 with transparent gaps around it,
  stretched to 320x72 game pixels (12.5x by 10x). At 1x the bilinear filter ramps the
  alpha across the gap's texel (the lip); the bicubic 4x steps at its edge, half a texel
  later, which at that stretch is the hole. A bilinear 4x base (`"base": "bilinear"`)
  reproduces the 1x ramp, since bilinear sampling of a bilinear upscale is the same ramp.

- **Compare a measurement against a baseline from the same build and route, run again,
  not a number from an older report.** Found on 2026-11-15 checking `--fps` with
  `--cel-shade`. The hideout walk (shop session, ticks 2200-2248) with outlines on had
  103 stray pixels a picture, against the design doc's 34 for that walk, which read as
  the outlines tripling them. The 34 was measured on an earlier build; the same walk on
  the same build without `--cel-shade` had 90.6, so the outlines added about 12 (fast
  limbs whose lines move further than their width in a tick). Mapping the stray pixels
  over the run (the torches, the save point's sparkles, the sweeping deckhand) agreed.
- **Before naming what stray pixels are, map where they are.** On 2026-11-15 the first
  `--fps` report put the world map's remaining stray pixels (64 a picture) down to the
  ship's propellers shrinking under a straight blend, from a look at one picture, and the
  next pass built rigid-turn blending for them. It changed the propellers' area by about
  100 pixels a picture and the stray count not at all (55 and 55). A histogram of where
  the stray pixels fall over 15 ticks put almost all of them in the fast-moving ground
  along the bottom edge and around the hull; the propellers turn about 15 degrees a
  tick, where a straight blend shrinks a blade by about 1%. The turn blending stays (it
  is right for faster turns), but the claim was wrong. Sum the mask of stray pixels over
  several ticks and look at it before attributing them.
- **When pairing draws between frames, pair the ones that did not move first, and keep
  them out of any cut test.** Found on 2026-11-15 adding colour and rotation blending to
  `--fps`. Stray pixels in the opening's typed dialogue (ticks 6195-6224) averaged 783 a
  picture: the speaker's name and the line slid into each other halfway between ticks.
  Each glyph is a quad with its own texture and the same texture coordinates, so every
  glyph has the same key; when a letter is typed in, the draws after it shift by one and
  the diff-like alignment paired each glyph with its neighbour. Pairing draws whose
  positions hash the same in both ticks first fixed it (12 a picture). That pass then
  hid a camera cut: tick 6464 (a cut to the throne room) turned away 47% of its pairs
  where the cut test wanted 50%, and its first pictures showed the old scene's armour
  flying into the new one. Unmoved pairs are now left out of the cut test, and a scan of
  every tick of the opening and the s35 sail and battles (debug=1) put real cuts at 35 to
  98% turned away and the fastest sweep at 26%, so the threshold is now 30%.
- **Before blending or caching anything per draw, find out where the game transforms its
  vertices: most of this game's geometry reaches GX already in view space.** Found on
  2026-11-15 building the `--fps` prototype (docs/design/high-frame-rate.md). The design
  blended each draw's position and projection matrices between ticks. The first blended
  run looked exactly like 30 fps: the stats said thousands of matrix sets were matched
  and blended a tick, yet captured pictures between two ticks were identical to the
  later tick in the moving areas. Cause: the Ninja chunk models
  (`src/engine/render/chunk_cpu.c`) transform their vertices on the CPU and send them as
  GX_DIRECT positions with identity matrices, so the blended matrices were identities.
  The fix blends the positions themselves, pairing each draw with one in the previous
  tick by its shape and texture coordinates. Pairing by the nearest draw of the same
  key made twins swap (wall panels hopping, a door swinging); an alignment like a diff's,
  anchored on draws unique in both ticks, fixed it (pixels far from both ticks: 916 to
  34 a picture in the hideout).
- **`--fps` pairs draws of one shape by their order, so copies of one model that come
  and go need an identity of their own, not one per model.** Found on 2026-12-07 removing
  the last 60 fps glitch of the boot intro's logo (docs/title-logo.md, "With `--fps`").
  Symptom: a solid "A" right of ARCADIA in the in-between pictures 1063_1 and 1065_1,
  after every card had been given a vertex count of its own (ded000b1). Cause: the scene
  draws each letter several times a frame with one model, the letter and its afterimages
  (`putmodel_ex_draw_afterimages`, 0x800BA220), so all of them had the same vertex count;
  aurora's `match_draws` aligned them by order, and the copies reach it sorted by depth.
  When the oldest afterimage was freed (every 2 frames), the rest shifted by one and the
  landed A paired with the copy that had gone. Found by a temporary log in the logo's
  model hook of each draw's afterimage node and matrix, 1057-1064: one model, the letter
  and up to four nodes a frame, the farthest gone at 1058, 1060, 1062 and 1064. The fix
  names each node from the game code while it is drawn (address, pose and frame) and
  gives it a vertex-count variant kept while it lasts; a new one takes a variant unused
  in this frame and the one before, so it pairs with nothing. Fixing the identity also
  fixed what nobody had reported: every new afterimage (every 2 ticks of the fly-in) had
  shifted the pairing too, and the incoming letter jumped to near its next place in the
  odd in-betweens 1025-1053. Tick pictures stayed byte-identical at 16:9 and 4:3.
- **When a pairing between frames looks wrong, log each pair with where both ends stood, and
  ask what order the pairs were chosen in: the nearest in draw order lets a newcomer steal.**
  Found on 2026-12-07 (Endymion: the clouds of the title's attract loop flicker, with and
  without cel shading; "the graphics are all kind of glitchy" at 60). Symptom: in the boot
  intro's cloud fly-through (`--fps 60`, ticks 960-1020) single in-between pictures drew the
  cloud puffs off their path and back, and a big translucent cloud vanished for one picture:
  984_1 (between ticks 983 and 984) had 119,077 blink pixels where its neighbours had under
  20,000; 30 fps and `SKIES_FPS=blend=0` were clean, so it was the replay's pairing.
  `SKIES_FPS=jumprel=0.2` nearly removed it (6,882), so wrong pairs were being blended.
  `debug=2` (extended to log each record's place, its partner's and the distance with the
  camera's move taken out) showed the cause: the field is rows of alike quads (one texture,
  4 vertices, a matrix each) about 85 units apart in depth, drifting about 10 a tick, and at
  984 a new far row (z -315) was drawn first. `match` let each record in draw order take the
  nearest previous one left, so the new row took the next row's previous records (84 to 169
  units away, inside `jumprel`'s half of 340), that row took the one behind, and so on: each
  puff was drawn half way to a neighbour between ticks. Two faults of the same kind were
  found the same day on the field walk (session 30, Nasrad, by the thread fixing seat
  flicker): at 5090_1 the plaza's bench backs folded flat, the bench strips (alike, 17 to 100
  units apart) falling to `match_draws`' last step, which weighed nearness on screen while
  the camera turned further than their spacing in a tick; and at 5034_1 Vyse was shredded,
  eight draws inserted ahead of his 412 having ended every run before it reached him, so the
  nearest of each shape paired his strips with others. The fix (aurora `replay.cpp`): records
  and the draws the runs leave each offer their four nearest, and the offers are taken nearest
  first; nearness is the nearer of on screen and where the previous one would stand had it
  stood still while the camera moved (each view against the last tick's at its place in the
  order), and closeness for the cut test is still judged on screen; a run of 4 or more picks
  up again past up to 32 inserted or missing draws. Measured as stray pixels (far from both
  neighbouring ticks, threshold 64) on in-between pictures at 1920x1080: intro 984_1 134,307
  to 16,086, 999_1 97,447 to 7,093, the mean over ticks 940-1340 21,989 to 20,158, none of
  the 400 worse by more than 7,200; Nasrad 5034_1 79,622
  to 60,590 and 5090_1 72,013 to 60,370 (what remains is the camera's pan, the same in every
  picture), no picture worse by more than 80; the world map and a battle (session 35, ticks
  14000-14060 and 15560-15640) mean 940 to 524, none worse by more than 410. Tick pictures are
  unchanged. The first build
  made the title logo flash (1046-1058, every other tick; stray pixels 17,806 to 50,573 at
  1054_1). Records were suspected first, wrongly: a debug=2 log of each record's texture
  beside its partner's showed a glow quad new at 1054 taking the logo's previous record (same
  key, other texture), and the logo's letters and trail tied at distance 0 and pairing by
  texture; fixing both (same-texture offers first; a record with two equally near partners
  left to the old pass) left the picture byte for byte the same. Bisecting the tunables on one
  picture did it: `resync=0` alone brought it back, and a per-draw dump (debug=3) of the tick
  showed 384 draws re-paired, the logo's light ribbons: strips of alike quads 1.3 units apart,
  two new draws ahead of one ribbon, and the resumed run lined each quad up with one 16 units
  off, because every skip "agrees" in a strip of alike quads. Requiring each resumed draw to be
  nearer its partner than its partner's neighbours did not change the picture; a run now picks
  up again only on draws that are not all alike. Two traps on the way: a debug log's last
  block was the tick after the picture (the run went one tick past it), and a draw dump that
  was compared against the wrong tick showed no difference at all. Rule: a greedy match must
  go nearest-first over everything, not in the order things were drawn, and nearness between
  frames should allow for the camera's own move; a structural match (runs, skips) must still
  check nearness where the structure is ambiguous; and bisect tunables on the one bad picture
  before theorising about which pairs are wrong.
- **A pair between ticks must agree on what it draws; where the motion is ambiguous, draw
  the tick as it is.** Found on 2026-12-08, stepping through the landing clips picture by
  picture after the first round. Each fault was a picture between ticks: runs of alike
  scenery quads lined up a quad off where the camera's turn culled some (Nasrad's parapet,
  4690-4801; the world map's roots, rocks and islands at dusk), now paired first where they
  stood still in the world; a new material taking another texture's record and its fog
  (4661, fogged black); digits paired
  with other digits (SP 16 to 17 drew both, live battle 12884; HP 1953 to 325, 13140);
  camera cuts to another view of the same deck that the rejected-pair count missed (13028,
  13030; found from the camera's turn now); an effect's five-stage strip paired with an
  additive spark (13138); a fountain's alike jet sheets pairing across layers (Nasrad 5131);
  the title's load box and save bars tearing, a row of alike tiles that slid further than
  they stand apart pairing each with another tile (4856, 5419, 5428, 5433), and then, from
  the first fixes for those, the save list tearing as it scrolled because the draw order
  shifted under it (5222, 5223, 5226: a scrolling list's own motion from the tick before
  tells a shift from aliasing); a shop sign's
  panel new in view taking another sign's 105 units away (5020); and Vyse turning round in
  one tick, his strips paired right but squashed flat half way (roaming clip, 4403); and,
  from the gameplay stretches after, a run of a ship cabin's alike faces going on one place
  off past a face new in view (Nasrad's harbour, 6107: a run must check its pairs' motion
  where keys cannot tell where a draw was inserted); Aika in pieces as a battle camera pulled
  back 20 units (12392: judge a pair's distance with the camera's move out too); seam cracks
  where a skinned character's strips, each turned along its own arc, parted their shared
  vertices half way (Fina 12383 and 12388, Vyse 5032 and 5037, the flyby's sails: strips
  that share a vertex must agree on where it goes); and a save point's alike rings crossed
  because the still passes' pairs did not count toward a run's length (roaming 862: a run is
  a run whichever pass made it); then three faults the next step-through found, two of them
  regressions of those fixes: the title's sliding "Loading completed." window, its ruled
  lines paired each with the next once still menu pairs counted toward a run (5428: a rule
  for world draws must not reach screen draws); a moth's shadow covered by the ship deck
  blended straight, because each still strip's own rigid fit parted far seams by rounding
  (31322: scenery that stood still turns by the camera's move, the same for all of it); and
  Aika's arm, swung round at the shoulder, snapped as a model turned round while her body
  blended half way in front of her forearm (12422: tell a limb from a model by what moved
  round it). Also: capture with
  `SKIES_FPS=fixed=1`, or late pictures are dropped and every label after a gap is a tick
  off. The cases, the evidence and the fixes are in
  [lessons/fps-pairing-round2.md](lessons/fps-pairing-round2.md).
- **Under --fast, a GX drain at a tick's end is not a free, and a free is not a reason
  to skip a replay unless the stream read the block.** Found on 2026-11-15 in the same
  work. The first `--fps` runs under `--fast --pace` replayed no tick at all: the stats
  counted every tick as "freed" because `settle_pipelines`' `skies_gx_drain` was being
  counted as a free. Closing the tick before the drain fixed that, and then 60 to 90% of
  ticks still freed some heap block. Counting the blocks freed against the game memory
  aurora's decode actually read (arrays, indexed loads, textures, palettes) showed 0 to
  10 of hundreds a tick were read; checking only those blocks for changes brought the
  ticks shown unreplayed to 1 to 2%.
- **A `--fps` replay decodes only the GX stream: anything the port draws by calling
  aurora's renderer directly is missing from it, and a stream command that pairs with
  such a call breaks the replay.** Found on 2026-11-15: the opening under `--fast
  --pace-from 8000 --fps 60` died at frame 8854, as a battle started, with
  `[FATAL: aurora::gfx] finish_current_offscreen called without an active offscreen
  pass`. The battle-start swirl copies the frame with a texture copy the console makes
  smaller than its destination; the port does that one itself (`skies_gx_copy_short`,
  `src/sdk/gx_copy.cpp`): it snapshots the EFB with `aurora::gfx::resolve_pass`, opens
  an offscreen pass with `create_pass` and draws into it with `push_custom_draw`, all
  outside the stream, then ends the pass with `GXRestoreFrameBuffer`, which is in the
  stream. The tick's first decode was fine; its replay met the end with no pass open.
  The fix marks such a tick as drawn outside the stream (`aurora_replay_skip_tick`) so
  it is shown as it is, and a replay that meets an unopened offscreen end fails the
  replay instead of the process. The other direct callers were checked: the capture
  tool runs after the tick closes, and `--bloom` and `--cel-shade` turn `--fps` off.
  Any new direct renderer call made during a tick must skip the tick the same way.
- **Before fixing how an effect animates, find which GX path carries the animation:
  count each candidate per draw.** Found on 2026-11-15 making Noxus's battle effects
  smooth under `--fps`. The report and the plan put their stepping down to texture
  coordinates written into the stream (GX_DIRECT TEX attributes), and the first pass
  built pairing, classes and blending for those. Noxus stayed at 0.75 (a third of the
  motion in one in-between picture). Counting the classes per tick over the opening, the
  s35 sail and its battles showed at most about 21 stream-coordinate draws a tick moving a
  little, none of them Noxus's; logging matched records whose indexed arrays changed found
  it: the vortex draws from indexed TEX0 arrays (S16, 8 fraction bits, stride 6; 5, 34
  and 66 entries) that the game rewrites every tick. Blending those arrays fixed it. The
  stream-coordinate blending stays, and is right for the few scrolls that use it.
- **Blend fixed-point vertex data in floats, and draw the blend as floats: blended back
  into the source format, a one-step change rounds to one of its ends.** Same work.
  Noxus's coordinates change by exactly one step (1/256) a tick, so a blend at 0.25, 0.5
  or 0.75 written back as S16 with 8 fraction bits lands on the old or the new value, and
  the step still happens in one picture: blending the arrays in place took Noxus only from
  0.75 to 0.61. Pushing the blended array as 32-bit floats, with that draw's pipeline told
  the attribute is now F32 (`AttrArray::replayType`, and the pipeline forced dirty for the
  draw and the one after), took it to 0.25 (worst picture 0.48), with blend 0 still
  pixel-identical (49 of 49 ticks).
- **A texture's data address is not its identity: the game rebuilds some textures at a new
  address every tick.** Same work. Telling a flipbook of textures from a still draw by the
  `GXTexObj` data pointer counted every text glyph as a texture swap each tick: the text
  code rebuilds its glyph textures at new addresses every tick with the same contents.
  Aurora's renderer shares a texture by content, so its handle, taken after the draw
  (`note_draw_textures`), is the identity to compare.
- **Most of this game's flipbooks cycle textures, not texture coordinates.** Same work.
  A sparkle, a jet or a puff is a still quad with fixed coordinates, moved by its
  matrices, whose texture changes (one effect cycles 6). Up to 84 draws a tick swap
  texture additively in the s35 battles; draws whose stream coordinates step by a whole
  cell are about 51 a tick at most. A cross-fade of flipbooks therefore has to rebind
  the previous tick's textures, not move coordinates; it is the opt-in experiment
  `SKIES_FPS=crossfade=1` (docs/design/high-frame-rate.md).
- **`--fast` turns `--fps` off: a full-speed scan of the replay needs `SKIES_FPS=fixed=1`.**
  Same work. The first scans for draw classes ran under `--fast` and logged no replays:
  `skies_frame_rate_configure` turns `--fps` off under `--fast` (fast mode draws no
  pictures to blend between), and `end_tick_frame` only hid a tick's frame when paced.
  `fixed=1` now keeps `--fps` on under `--fast` and hides every tick, so each is replayed
  at blend k/n.
- **Aurora drops a GX register write that repeats the value it has cached, so a state
  changed behind GX's back is not restored by setting it again.** Found on 2026-11-15
  while cutting `--widescreen`'s parked menu panels to the 4:3 area. The cut set the
  scissor in render pixels (`GXSetScissorRender`, which writes the hardware rectangle
  without updating GX's own copy), and the restore re-sent the game's scissor through
  `GXSetScissor`. That compared equal to the cached BP register value and was skipped
  (`regs.cpp`, the BP write path around line 961), so after the first cut 2D draw
  everything after it, the 3D field included, stayed clipped to the centred 4:3 area:
  the field's side areas were black in the first test captures. Restoring through `GXSetScissorRender` too (the game's rectangle read with
  `GXGetScissor`, scaled to the frame) fixed it, and `widescreen.c` caches which of the
  two it set last so it writes once per change. Set and restore a state through the same
  path, or force the write.
- **A widescreen rule keyed on one primitive's position can't tell a box parked off
  the screen from a box on it with an end hanging off: let the drawer, which knows where
  its box is, decide.** Found on 2026-11-23 from Endymion's 16:9 capture of the title
  Load screen (Android at 1920x1080 and the Mac): a tan sliver at the wide frame's very
  left edge, level with the No button, whenever Yes/No was up (title Load and in-game
  Save, card mode and `--save-files`, 16:9 and 21:9). The Yes and No boxes are
  `save_display_draw_titled_box`'s (fn_801A5D08); they rest at x 4 and -8, so the No
  box's left end is a quad at x -8..8 (its shadow -8..10), cut at x 0 at 4:3 as on the
  console (Dolphin shows the same). The offside rule (`skies_widescreen_offside`, made
  for the same boxes waiting at x -240, their shadow reaching 11 pixels onto the torn
  edge) moved every quad from left of 0 to at most 16 in out by (k - 1) x 320 and drew
  it under the game's scissor, so the No box's end showed its 8 hidden-at-4:3 units at
  the wide edge and left a notch at the old edge. A temporary log of each moved quad's
  rectangle and each box's x (`+0x04`) named it: 268 frames of `-8..8 y -110..-52`.
  The box now turns the rule on only while its x is the one it waits at (`lbl_8034B768`,
  -240; the panel record snaps x to its target when a slide ends). 4:3 captures stayed
  pixel-identical (101 frames), and the wide ones changed only in the Yes/No frames' left
  area. `--trace-2d-callers` names the drawer but rounds rectangles to 8 toward zero, so
  a quad at -8..8 shows as `0..8`: log the real numbers when the edge is what matters.
- **A picture drawn over the whole screen is not a fill: keeping its shape at a wide
  aspect means drawing it as at 4:3, cut at the 4:3 edges, and repeating its edge
  columns, not stretching it and not drawing its overscan.** Found on 2026-11-23 from
  Endymion's report that the boot intro's text looked stretched with `--widescreen`.
  `--trace-2d-stretched` (a filter on the 2D caller trace: textured primitives the
  spans-the-screen rule widens, with their rectangle before the stretch) showed what it
  is: one 512x512 C4 texture holding the rendered lines, on a quad at x -32..672 drawn
  by `effect_quad_draw_fullscreen` (fn_800A1BA4) for `fullscreen_quad_effect_task`.
  It is a picture, not font glyphs, so the rule, which widens anything reaching both
  sides of the screen, made the letters a third wider at 16:9. Dolphin's widescreen
  hack does the same. A sweep of the boot, the attract to frame 9500, the four replay
  sessions, the credits and a Game Over found two more from the same drawer: the
  attract's five story pans (512x512 CMPR, x -48..688) and the opening's emblem
  (1024x1024 CMPR, x -32..1088). Everything else stretched (8x8 grey, 64 and 128 C4
  smoke, the screen filter's and battle screenshot's frame copies, fades, parchment
  tiles) may stay stretched. A general rule by texture size failed: the screen filter
  samples map 2 while map 0, the only one the port tracks, holds a stale 256x256 moon
  texture, and frame copies are as wide as pictures. So the drawer opts in
  (`skies_widescreen_picture`). The first try drew the picture uncut and grew its edge
  columns, which suited the intro and pans, but the emblem's quad runs past the 4:3
  right edge into the texture's unused white, and that white showed as a light bar at
  16:9 and 21:9. Cutting the quad at the 4:3 edges, with u interpolated there, and
  growing the sides from those columns fixed it. 4:3 stayed pixel-identical (95
  attract frames). Ask of any widened picture what lies past its 4:3 edges in the
  texture.
- **A "cast to smaller integer type" warning in game code is a host address cut to 32
  bits, and on the Mac no host address fits: read each one.** Found on 2026-11-15 while
  merging engine/render. `fn_80298034` (a texture's file name with its extension) found
  the name's last four characters with `(unsigned int)length + (unsigned int)resource`,
  and the indexed strip drawers for vertices with a packed colour (`fn_8029DEDC`,
  `fn_8029F0F8`, `fn_8029F680`, `fn_8029FE0C`, `fn_802A02E8`, `fn_802A07C0`,
  `fn_802A0DE8`) stepped through the colour column with `(u32)colors + index * size`.
  Neither had ever crashed, which looked like proof that addresses were low. They are
  not: the binary's `__PAGEZERO` reserves the first 4 GB, code sits at 0x10005E19C and
  the heap higher (0x7ACCB6A080 in a log). The functions had simply never run:
  breakpoints on `fn_80298034` and its only caller `fn_800079AC` (the loader for a
  texture that is its own file on the disc; retail data takes the three archive
  loaders) counted 0 hits over all four replay sessions. The strip drawers were not
  traced; that they cannot have run either is inferred, since a cut address lands in
  the reserved 4 GB and faults. Both are fixed to step the pointer. The warning's other
  sites have all been read since: one more was real (`fn_80150B24`), and the rest are
  marked, so the build now prints none
  ([triage](lessons/pointer-narrowing-triage.md)). A function no session reaches proves
  nothing by not crashing.
- **Under --fast, wait only for the pipelines a frame draws with, never for aurora's
  warmup.** On 2026-11-11, the first play session after the macOS 27.2.1 update (session
  32, `play.sh`) sat on a black window before the SEGA logo for well over 30 s; later
  launches were quick. Cause: `settle_pipelines` (src/host/vi.c) held each `--fast`
  frame until aurora's `queuedPipelines` reached 0, and that count includes the startup
  warmup, which compiles every pipeline in the pipeline cache (2,681 configs that every
  build and session had added, 2,542 pipelines). With Metal's shader cache warm the
  warmup takes 1.1 s; the OS update emptied that cache, so the first frame waited for a
  full cold compile. Found by sampling the live session (game loop already running, so
  the stall had passed) and then timing cold starts with
  `$(getconf DARWIN_USER_CACHE_DIR)com.apple.metal` moved aside: removing aurora's own
  `dawn_cache.db` changes nothing, because Metal's cache still hits. Evidence, 400 frames
  from boot: 93.6 s cold before, 21.8 s cold after (16.9 s warm), captures at frames
  20-1200 identical to a warm run. Fix: aurora counts `requestedPipelines` (queued
  because a draw asked, or promoted out of the warmup) and the port waits on that; the
  warmup carries on behind the game under a "Compiling shaders... N left" notice
  (src/features/graphics/shader_notice.cpp). A cold start still spends about 5 s before the first
  frame, outside `settle_pipelines`. Whole-run wall times of fresh builds varied by 5-10 s
  even with warm caches, so time the startup log lines ("first frame presented", "frame N
  waited", "shader pipelines compiled"), not whole runs.

- **naga validating a generated WGSL shader doesn't mean Metal compiles it: keep
  generated identifiers prefixed.** The `--bump-map` height helper took a parameter named
  `bias`; every naga check passed, and on the Mac (2026-11-10) each run died at the
  first bumped draw with "ShaderModuleMTL: Unable to create library object ... called
  object type 'float' is not a function": in the Metal translation the parameter shadowed
  the `bias()` sampling option. Renaming it fixed it. Because aurora's pipeline cache
  rebuilds every cached pipeline config at startup, runs *without* the option crashed
  the same way once a bump run had filled the cache. Prefix names in generated code
  (`bump_...`), and test a shader change in one Metal run before anything else uses the
  shared cache.

- **Vertex normals don't tell characters from scenery: the field's walls carry them
  too.** `--bump-map=scenery` left out every draw whose vertex format has `GX_VA_NRM`, to
  keep faces flat; on the Mac (2026-11-10, Alfonso's Valuan ship's save room, `--fast`
  captures) it was pixel-identical to the effect off, because the room's walls, crates
  and floor also carry normals. Keying on a position-matrix index (`GX_VA_PNMTXIDX`,
  skinning) failed too: Vyse isn't drawn with one. The option was dropped
  (docs/bump-mapping.md); any filter on draw state needs a capture showing it splits the
  scene the way intended before it ships.

- **Before chasing a CPU number, check which process it is; then profile with `sample`.**
  Endymion's Activity Monitor showed skies-eternal at 59.5% CPU with 12 threads
  (2026-10-28). PID 9709 was not his game: it was another thread's `--fast` lldb replay
  (fog investigation), which runs frames as fast as the host can. His play copy sat at
  19-25%, nearly all on two threads, the game thread and aurora's render worker. `ps -M`
  and `top -pid` on the live game, then `sample <pid> 10` on a separate copy (run.py,
  card copy, load-save route) found no spin loops (SDL_DelayPrecise about 1% of a core).
  Two thirds of the game thread's own time, 286 of 398 busy samples (about 9% of a
  core), was self time in aurora's `texture::end_frame`, which ran `sweep_object_caches`
  every frame. Every `GXInitTexObj` takes a fresh object id and the game re-initialises
  its texture objects each frame, so the per-object cache keeps 600 frames of them:
  about 80,000 entries in 262,143 slots standing in a field, and a peak of 488,852 in
  1,048,575 slots on the opening route through Pirate Isle, all walked every frame. The
  fork now sweeps every 64 frames and rehashes a map once it is under a quarter full
  (aurora 947f28a): end_frame fell to 2 samples, the game thread to 136, the process
  from about 12% to 9-10%; the RNG trace and 20 captures over 6,000 `--fast` frames were
  byte-identical. The render worker (Dawn encoding Metal commands, about 10% of a core)
  is now the busiest thread. The entry count itself (memory, hashing per lookup) is
  still open.
- **A port-made block in the game heap dies with the scene: allocate it per use, not
  once.** The Grendel ship battle in Endymion's session 24, soaked with the party
  invincible, crashed at frame 130,253 in fn_802939C4 reading a motion key array at
  0xFFFFFFFF. The motion (Grendel's state-2 animation, guest 0x91AC90E8, entry 2 of its
  55-entry table) was fine when the battle loaded it; from frame 117,025 something wrote
  draw-state records into it every frame. A watchpoint on the bad word caught
  fn_801CAD3C under fn_800A4924 (the trail-particle effect) writing its render context.
  The override kept that context in a game-heap block allocated once and held in a static
  (retail builds it on the stack, which has no guest address on the host). Free logging
  on fn_801E15FC showed the block (0x40 bytes at 0x91AD6280) freed at frame 100,856 by
  fn_801E1D30, which frees every allocation on the arena list at a scene change; the
  battle's files were then loaded over it, and the effect kept writing through its stale
  pointer. The context now lives in a block allocated each time the strands draw and
  freed after them (PR #107). Any port-made stand-in for retail stack or static memory
  that has to live in MEM1 must not outlive the scene that allocated it.
- **Aurora reads a draw's textures and vertex arrays after the GX call; what a draw
  points at must outlive its processing.** Under ASan, draws read game-heap memory the
  game had freed (commit 8b9aef8): retail GX consumes the data at the call, aurora when
  its FIFO processor reaches the draw. The game heap's free now processes pending GX
  commands first (`skies_gx_drain`).
- **An SDK call the game polls in a loop must let pending interrupts run.** The game
  waits on the retrace count and the DVD drive status in loops that never exited;
  retrace runs on a field clock at the NTSC rate and is delivered when polled, and
  `DVDGetDriveStatus` delivers pending interrupts (commits 9e2a208, 5c3d3aa).
- **Retail buffer sizes encode retail's encoding; size from the host's.** The
  display-list recorder wrote past its arena in field scenes (commit c0280ed): aurora's
  display lists are much longer than retail's (a field's reach 0.5 MB each), and the
  recorder, given retail's length, ran 0x20 bytes past the space left after its header.
  The arena and its heap are four times retail size, and the recorder gets the room
  actually left. Likewise the GX bridge bounded each indexed array at 64K entries per
  strip and overflowed aurora's per-frame storage; each is now sized to the highest
  index the primitive uses (commit aac1737).
- **Aurora's SDK stand-ins don't always honour the SDK's optional arguments.** The
  memory-card probe crashed at boot: the game passes NULL for CARDProbeEx's size
  outputs, which the SDK allows and aurora writes through; an adapter passes real
  variables (commit 583045e). Check NULL handling when a call crashes inside aurora.
- **After a crash, clear aurora's pipeline cache before debugging rendering.** A crashed
  run stored a bad entry in `pipeline_cache.db` (macOS: `~/Library/Application
  Support/Skies Eternal`), and the bad setting persisted across runs; delete the file
  and the game rebuilds it.
- **A host stand-in that reads an SDK object must read the layout of whoever filled
  it.** The world map's cloud walls were missing. They are the 20 fldStorm1 objects
  (fn_800DCB78), not fldAsterWall: killing each family's tasks in Dolphin (state 0xFF
  at +0x19) found which one removed the wall. Their alpha is texture × vertex × a lit
  channel with distance attenuation (fn_80231688, lights 6 and 7 from fn_8023182C).
  fn_8023182C fills its light objects through aurora's `GXInitLight*`, which writes
  aurora's layout (`GXLightObj_`: colour, a0-a2, k0-k2, position). It then reads k
  back with GXGetLightAttnK, divides it by 300 and stores it. The port's
  `fn_8024F4D0` read the SDK's words 7-9, which in aurora's layout are the light
  position (0, 0, 100). So k became (0, 0, 0.33), attenuation about 0.33·d², and the
  walls faded to nothing. It now calls aurora's GXGetLightAttnK. How it was found:
  traces showed the vertices, UVs and clip planes matching Dolphin. Forcing the draw to
  flat white showed the geometry. Bisecting forced states and TEV alpha inputs left
  only the lit channel, and only its distance attenuation (k0-k2). Dolphin's light
  objects gave k0 = 0.0033. When a draw is invisible, force it visible first, then put the states
  back one at a time.
- **Play the game to find crashes no route reaches; record the session so it replays.**
  Endymion sailed the world map by hand (`--fast --pace --record-pad`) and the first
  discovery, the Pirate's Grave, crashed at once. His save and an lldb watchpoint on the
  bad record found three bugs in a row, each further along the same event:
  - A script task record (0x34 bytes, retail layout) built on the stack by fn_8020EF30
    (and fn_8020DBC4) from the decomp's view, with host pointers at +0x08/+0x0C/+0x2C/
    +0x30. Every later field moved 8 bytes, so fn_80210F74 copied a record with type 0
    (the script `if`) and a null cursor; fn_80212130 ran `if` on it and faulted reading
    address 4. The watchpoint on the record's +0x20 named the writer.
  - The discovery effect's 0x88-byte state (src/game/include/effect_state.h), allocated by
    fn_8020DBC4/fn_801F5468 and run by fn_8011F000 and nine passes: three host layouts
    across the thirteen functions, each with its own pointer offsets. fn_8012061C read
    its owner at host +0x48 and faulted at 0x38, then fn_8011FE2C read the particle array
    as a host pointer and faulted at the retail address 0x802B322C. Everything is now
    on retail layout with guest addresses. The layout transform refused the family
    because actor +0x25C is declared a host record for other kinds of actor; the views
    were edited by hand.
  - The journal card's title and description: fn_8020DA2C wrote the text node's colour
    as bytes 0xFF, 0x20, 0x10, 0x08, which the drawer reads as the packed word 0x081020FF,
    alpha 0x08 (the same fault as fn_8010CC74's speaker name). With the word written,
    the card matches Dolphin pixel for pixel; the event plays frame-aligned with Dolphin
    from the same save (loaded into Dolphin's GCI folder).
- **A watchpoint from a guest address survives ASLR.** Host addresses of MEM1 change
  between runs, but under `--fast` the guest address of an object does not: read it
  once (`skies_guest_address`), then in the next run convert it back with
  `skies_host_address` from a breakpoint near the frame and set the watchpoint there.
- **A frame copied into part of a texture leaves the rest of that texture live.** Once
  it stopped crashing, the world-map panel drew black boxes where Dolphin draws
  parchment. The texture it binds (key 0x1869E, a 1024x512 RGB5A3 atlas) is also the
  frame-capture destination of fn_80226D14: the capture fills its left part, and the
  menu art loaded from the disc fills the rest. Dolphin's texture dump of that atlas
  showed both halves. Aurora maps a copy destination's whole texture to the copy, and
  the port's adapter for short copies (`src/sdk/gx_copy.cpp`) cleared everything
  outside the copied rectangle, on the belief that nothing sampled it. The adapter
  now fills the target with the destination's RAM texels (decoded in the copy's
  format, cached by a hash of the bytes past the copy signature) before drawing the
  capture over its corner. A temporary print of the bound texture's header in
  fn_80297DC8 gave the key, size and format to look for in the dump.
- **A copy's alpha depends on the EFB's pixel format; a composite that stands in for a
  copy must keep the destination's own alpha.** Endymion saw the save list draw the
  party's portraits as white squares, and the card icon as "a mish-mash". Both come from
  the menu atlas the screen capture writes into. The port's composite (the atlas's RAM
  texels plus the captured corner) went through aurora's GXCopyTex, which makes every
  texel opaque unless the pixel format is RGBA6 (the game runs RGB8). The portrait frame
  is white with a transparent centre and is drawn in front of the face, so with its
  alpha lost it covered the face with white. The composite now copies with RGBA6 and
  draws the captured corner opaque, as retail's RGB8 copy makes it. How it was found:
  the faces' UVs drawn large sampled the faces, so the white came from another draw; the
  atlas drawn on screen showed the composite intact; decoding the frame's RGB5A3 texels
  showed its alpha. Wrong turns: a stale-RAM refresh (the hash never changed), and a
  vertical flip read from a debug quad drawn half off screen.
- **A text control byte gets no glyph; the caller already skips it.** Dialog text
  carries control bytes such as 0x01 with no glyph, for which retail returns an
  unassigned one; the port returns none (commit c9c61ea).
- **Draining aurora's GX FIFO in the middle of a tick changes what the live tick reads
  from texture memory; put markers in the stream instead.** The first view and task
  markers for `--fps-lead` (aurora_replay_view and aurora_replay_task) drained the FIFO
  so the replay knew which draws came after them. With them on, the hidden tick picture
  in the hideout differed from main's by about 3,800 pixels (up to 141 levels) on every
  tick, all in the right torch's flame, which showed another flipbook cell. The drain made
  the live tick decode task by task, so it read the flame's texture before something later
  in the tick rewrote it; without the drain the whole tick decodes at its end. The replays
  still decoded at the tick's end, so the shown pictures were unchanged and blend=0 no
  longer equalled the tick (on the sail, where nothing rewrites a texture mid-tick, it
  still did). Found on the Mac by comparing frame_N.png (the tick) against main's at
  hideout ticks 2199 to 2249. Fix: the markers are aurora subcommands in the stream
  (GX_AURORA_REPLAY_VIEW, GX_AURORA_REPLAY_TASK), decoded in order with the draws, and
  nothing drains. The rule: anything that must sit between draws goes in the stream.
- **A commit that touches a submodule's folder can put its pin back; check the pin in
  every commit's diff.** 96cfcb0 (widescreen docs) committed a stale aurora checkout and
  moved the pin from 183ed08 back to 4216228, so aurora_replay_mark (used by
  cel_shade.cpp) was missing and the full build did not link. ae5f649 restored it. Before
  committing in skies-eternal, `git diff --cached --submodule` must show no
  `extern/aurora` change unless the commit is the pin bump.
- **An ImGui screen meant for a controller must put the nav cursor on its default
  button and show it; focus alone does nothing.** The launcher called
  `SetKeyboardFocusHere()` before Set Sail on its first frame, but ImGui's nav init on
  the new window took the window's first item instead, Classic voyage, whose press
  overwrites the saved settings with a preset. And ImGui 1.91 activates the focused item
  only while the nav cursor is visible (`NavUpdate` checks `g.NavCursorVisible`), which
  focus set by the API leaves hidden, so Enter, Space and A did nothing at all until a
  direction was pressed. Found on the Mac 2026-11-20 by logging `GImGui->NavId` against
  the buttons' ids each frame (frame 2: Classic voyage's id, not Set Sail's). The fix:
  `SetItemDefaultFocus()` on Set Sail, `SetKeyboardFocusHere(-1)` until
  `IsItemFocused()`, then `SetNavCursorVisible(true)`. After it, one Return sails. Test
  a screen like this with a key press (osascript `key code 36`), not only a click: an
  osascript `click at` is an accessibility press that SDL never sees, so a click test
  needs a real CGEvent (`CGEvent(mouseEventSource:...).post(tap: .cghidEventTap)`).

## Working at scale

- **Measure a worktree's build/ by the space deleting it frees, not by `du`.** Every Mac
  session gets its own worktree, and their build/ folders filled the disk (2026-11-17:
  about 2.5 GB free, with 60 worktrees). `du` said lipsync-test was the biggest at 9.9 GB,
  but 9.7 GB of it was the HD texture pack (`build/lipsync/pack`, 15,487 PNGs), each file
  hard-linked from 8 places, so deleting that folder frees 0.34 GB. The space was in
  ordinary builds and captures: idle build/ folders and 11 retired worktrees gave back
  22 GB (79.9 to 101.8 GB free). `tools/disk/worktrees.py report` lists each worktree
  with the processes in it, uncommitted and unpushed work, and the space its build/
  really frees; `clean-builds` and `remove-idle` (dry runs without `--apply`) reclaim
  it. Check a detached worktree's submodules too before removing it: aurora commits made
  in a worktree live in that worktree's own module clone until pushed to the fork
  (itsendymion/aurora).
- **A field's name comes from what consumes it, not from the note of the function that
  sets it.** The battle character state's float at +0x164 was "speed" in five functions'
  markers and names (`fn_80011160`, `fn_80011208`, `fn_80011370`, `fn_80011394`,
  `fn_80011400`: "limit a speed by the nearest actor", "stops one actor (speed 0)"), all
  from the decompiled source of `fn_80011208`, which only writes it. Merging the record's 89
  per-function views into one type (2026-12-10) put every use of +0x164 side by side: two
  other views called it alpha and intensity, command tasks step it between -1 and 0, and
  its one reader is the character draw, which hands it to `fn_80018B80` and skips the
  clip draws at -1. It is the character's fade, and the five functions fade the
  characters the camera's eye comes near and draw them in full again; they are renamed
  (`battle_camera_fade_characters_near_eye`, `battle_character_unfade`, ...). Before
  naming a field, list every use of its offset across the record's views and find the
  reader.
- **A per-function view can be reused for another record in the same function.**
  `fn_8008DC1C`'s view of the battle state (`id_02`) was also cast onto a grid piece's
  slot 0 (`battle_piece_tasks[...]`, whose +0x02 is the piece's kind): merging the view
  into BattleState by its name would have called a piece a character state. Merge a view
  only where each use is traced back to where the record lives (here: the character list
  and `fn_800215EC`, then slot 0, then +0x50), and read the uses that are
  not.
- **A hand-written copy of a raw-offset read keeps retail's number of loads: count the
  dereferences against the decomp.** Opening Options from the field menu crashed
  (2026-11-18, Endymion's play session 38, frame ~42,165: EXC_BAD_ACCESS at 0x15 in
  `settings_screen_run_phases`, 0x8017A040). The decomp reads the screen's record as
  `*(u8 **)(*(u8 **)((u8 *)lbl_8034710C + 0x24))`, two loads: the root's slot pointer,
  then its first entry. The override written for decision 0012 (a7b42a3c, 2026-10-05)
  turned the inner read into the named field but kept the outer cast, writing
  `*(u8 **)lbl_8034710C->slot_24[0]`: three loads. The function's first line had it right
  (`state = lbl_8034710C->slot_24[0]`), so the help text showed; phases 3, 12 and 18 took
  the record's first 8 bytes (0x11, then a zero selection word) as a pointer and faulted
  reading +4. Found from the crash report's line number and a side-by-side read of
  `src/matching/fn_8017A040.c`. The same-code check could not see it: it compares the port
  with itself, and the slip came in with the override, a month before the import. It hid
  because no run had opened Options. A grep for a cast dereference of a `->slot_NN[0]`
  (`\*\([A-Za-z0-9_ ]+\*+\) *[A-Za-z0-9_]+->slot_[0-9A-Fa-f]+\[0\]`) over src/ finds no
  other case.
- **Sweep a bug class instead of fixing one crash per run.** One run is 15 to 20 minutes
  under ASan. A libclang survey of all 1,064 constant-size allocations against the host
  size of its users found 24 overflows at once, plus the menu payload family that became
  decision 0012 (about 260 menu units rewritten to retail layout).
- **Find views that moved by computing their retail offsets, not by reading names.**
  `u8 pad[8]; Parent *parent; u8 pad_0c[0xc]; u8 flags_18` puts the flags at host +0x1C;
  laying every struct out at both pointer widths found 25 such views at once, among them
  the battle teardown (fn_80009FD8), which never killed the battle's tasks:
  [docs/lessons/task-header-views.md](lessons/task-header-views.md).
- **Changing a callee's parameter types moves arguments that go on the stack.** Apple's
  arm64 ABI packs arguments after the eighth integer one at their natural size, so
  once the `widen` transform made a definition take `int`, every caller still
  declaring `u8` there passed that argument, and each one after it, at the wrong
  offset. MusyX's macStart (16 parameters) is also declared by its retail name
  fn_80278464, which no rule keyed by name saw. `tools/port/prototypes.py` now checks
  stack-passed parameters; check the callers whenever a signature changes.
- **Parallel agents need disjoint ownership and a handoff channel.** Claim a unit
  before writing it (`mkdir claims/<unit>`); leave notes for units others own; then
  reconcile every note against the final files, since owners apply some notes and not
  others.
- **Triage a sweep's hits in parallel, then turn its false positives into rules.**
  The first `endian` pass reported 89 functions; five read-only triage agents found the
  seven real ones in about ten minutes, and their notes became the check's rules:
  [docs/lessons/byte-order-sweep.md](lessons/byte-order-sweep.md).
- **libclang gives every cursor of a macro expansion the macro's use as its extent.**
  Reading operators from tokens, `layoutcheck.py` saw no `*` or `+` inside a raw-offset
  macro, so fn_801E5F8C's 8-byte actor-slot reads went unreported; operators now come
  from the AST: [docs/lessons/actor-slot-width.md](lessons/actor-slot-width.md).
- **Sweep a retail-layout heap object with `layoutcheck.py heap`.** fn_80113AF0 read the
  actor's +0xE8 motion slot as eight bytes and crashed on the ladder (~24895); the heap
  check found 21 such units at once. Add an object's access paths to `heap_objects`
  in `config/layout_checks.json` when a crash shows a new one:
  [docs/lessons/actor-slot-width.md](lessons/actor-slot-width.md).

- **A prototype that disagrees with its definition is silent across units; check them
  mechanically.** Once headings were right the battle camera sat tilted (PR #28): 64
  declarations passed `float` to SDK math functions that take `double` (atan2, sin, cos
  and others), so the callee read the wrong register. All were corrected, and
  prototypes.py now checks the bridge too (decision 0013).
- **Narrowing a parameter is the callee's job on PowerPC and the caller's on PC.** The
  first battle hung once headings were correct (PR #28): a declaration passed `int`
  where the definition takes an 8- or 16-bit value, and arm64 and x86-64 callees assume
  the caller narrowed, so out-of-range values became garbage. About 1,790 declarations
  (1,320 in overrides) mismatched. The `widen` transform (PR #31, decision 0013) widens
  each narrow parameter to `int` and narrows it on entry: 723 decomp and 136 SDK/MusyX
  definitions, plus 341 overrides and the bridge wrappers by hand; 73 narrow return
  values remain. A check fails on new mismatches.
- **A narrow result is extended by the PowerPC callee and by nobody on x86-64.** 60
  declarations of 31 functions read an 8- or 16-bit result as 32 bits (fn_80078478's
  `u8` declared `s32` by eight callers). Apple's arm64 callee extends the result, so the
  Mac never showed it. On x86-64 `unsigned char f(int x) { return x + 1; }` is
  `lea 1(%rdi), %eax`, which leaves bits 8-31 to the caller. Found by a libclang pass
  over every declaration's result type against its definition's. Fixed at the
  declarations (the `prototype` transform and the overrides), and `prototypes.py` now
  fails on a new one (decision 0013, "Integer results").
- **Scan every caller when a record turns out short.** fn_801C5398's 0x24-byte stack
  record for fn_801CAD3C's 0x28 bytes was found by ASan; the plan listed about 120 other
  callers as unchecked. A libclang pass over all 121 calls of fn_801CAD14/fn_801CAD3C
  printed the size of each record passed. Two more were 0x24 bytes on the stack
  (fn_8012092C, a decomp unit now overridden, and the fn_80046DE4 override). Five passed
  records embedded in larger structs or 0x28-byte globals, which were fine, and one an
  0x28-byte allocation.
- **After the second bug of a kind, write the check that finds every instance and gate
  CI on it, with a ratchet list.** A week of layout bugs (the camera table, the face
  table, Fina, the door, the rope jump, the HUD label) each turned up only when a run
  reached its scene. `layoutcheck.py` `tables` and `views` (PR #36) run in the
  configuration checks with no disc; with that week's fixes reverted they caught 6 of
  the 8 table bugs, and they found 63 latent ones, listed as `known_bugs` in
  `config/layout_checks.json`, where an entry that stops reproducing fails CI so a fix
  must remove it. Decision 0014 is the long-term fix.
- **Ask the pointer flow a narrow question.** Which view is a task is a fact of the
  whole program (a callback's parameter is a task because the scheduler calls it with
  one), but a full points-to solve over 282,000 constraints joined one task object into
  25,000 variables' sets through unknown-offset cells and generic routines. Following
  kinds (a load from a task yields only what the header says the field holds) answers
  in 2 seconds and reaches 316 callbacks:
  [docs/lessons/layout-transforms-task-views.md](lessons/layout-transforms-task-views.md).
- **Retire an override on identical IR, not identical instructions.** A unit forwarding
  an `int` where the override forwards a pointer compiles to the same arm64 code and to
  different x64 code; 22 overrides were in that state
  ([case](lessons/layout-transforms-task-views.md)).
- **Size a class of overrides from the diffs, not the README rows.** 411 rows say "task
  header at host layout; actor and script state at retail layout", but `fn_8008C7B0`'s
  only change is one pad ([case](lessons/layout-transforms-task-views.md)).
- **Follow a task's slots per family, and the scheduler's call through a local copy.**
  Tasks of no known family sharing one set of slots made 3,335 views see every kind of
  object at once, and `fn_80226060`'s `callback = task->callback; callback(task)` bound
  every callback to every task:
  [docs/lessons/layout-transforms-guest-addresses.md](lessons/layout-transforms-guest-addresses.md).
- **Measure a family's yield before building its transform.** The script command records
  and battle resource entries took 214 seeds and a new rewrite rule and retired 14
  overrides: the rest also retype carrier words and prototypes by hand
  ([case](lessons/layout-transforms-guest-addresses.md)).
- **Remote Control on the Mac only sees typed messages**, not card taps.

- **A cast view of an array is a pointer, so `sizeof` of it is 8.** When a merged source
  declares a symbol once, `unify.py` leaves a function that saw another type reading it
  through a cast (`((u8 *)&lbl_80311C4C)`). The controller reset fn_801D722C cleared
  its state with `memset(lbl_80311C4C, 0, sizeof(lbl_80311C4C))`, and with the view put
  in both places the size became `sizeof(u8 *)`: the pad records' clear shrank from
  0x70 bytes to 8 and the rumble state's from 0x1C to 8. Nothing failed to compile.
  `samecode.py --asm` reported the function, and its difference was two immediates
  (`movl $112, %edx` to `movl $8, %edx`), which is why every reported function's
  difference is read and not assumed to be a renamed helper. `unify.py` now writes
  `sizeof(u8[0x70])`, the size the function declared, wherever it casts an array.
- **The declaration a merged source keeps is the one the loader swaps by.** Machine code
  cannot show this: the code is the same whichever declaration is kept, and only
  `config/retail_data.json` changes. In game/field's effect objects, two functions read
  `lbl_802B0E30` as sixteen floats (an identity matrix they copy) and two index the
  names that follow it from the same label as `const char[]`. Two against two, `unify.py`
  kept the first, the bytes, and the image's swap program lost 64 bytes
  (`[18000, "w", 40, 4]` became `[18064, "w", 24, 4]`): the matrix would have loaded
  big-endian. The ops comparison after `datalayout.py generate` caught it. `unify.py`
  now keeps a declaration that names the scalars over a view as bytes, whatever the
  count.
  The same holds for size. Three field words (`lbl_80346C38`, `lbl_80346E30`,
  `lbl_80346E38`) are an `s32` to most of their functions and a `void *` to one each;
  as pointers they had eight bytes of their own on the host. Kept as `s32`, they went
  back into the image as four, and the one function still stored eight through its
  cast, over the next word. `layoutcheck views` did not hit: it reads declarations, not
  casts. So a pointer view is kept before any other, and after every merge the symbols
  list of `config/retail_data.json` is compared as well as the swaps. What the kept
  declaration still loses (a file's .rodata base that one function reads as a vector)
  is pinned in `config/data_layouts.json`.

- **A function with a description and no body still links.** `linkgen.py` gives every
  retail function nothing defines a stub that traps with its name, so the game builds
  and runs until something calls it. fn_800B2DC0 and fn_800B2E84 (start and reset a
  node of a radial mesh; storms and the effect-mesh actors call them) were two such
  files: the comment said what the function does and where the host layout differs,
  and the file ended at `#include "guest.h"`. They had been that way since before the
  import, and no recorded session reached them. They showed in two places nobody read
  for this: `docs/inventory/BOOT.md` lists them under "Other retail functions", and
  `unify.py` stopped with "cannot find the definition" when their source was merged.
  Read BOOT.md's "Other retail functions" as a list of calls that will trap.
- **A call through a cast to a function in the same file is rewritten by the optimiser,
  argument by position.** After `src/game/field/level_up_panels.c` was merged, the
  release build hung on the field level-up panel: in the opening replay every capture
  from frame 21500 showed "Incremus was learned! / Sacri was learned!" with Aika's RANK
  UP, and the RNG stopped advancing at frame 19660. The same-code check had passed, and
  so did the ASan build. The cause was two calls in `update_entry` (fn_800E6554):
  `((void (*)(f32, s32, s32, s32, s32))fn_800E88FC)((f32)(s16)whole, i, ...)`, where the
  definition is `fn_800E88FC(int row_wide, s32 first_item, s32 second_item, s32 slot,
  f32 depth)`. While the definition was in another file the call worked on arm64 and
  x86-64, because floats and integers travel in separate registers. With the definition
  in the same file, the optimiser turns the call into a direct one of the definition's
  type and reuses each argument's bits for the parameter in the same position when the
  two are the same size: the float's bits became `row_wide`, the slot became `depth`
  (`fmov w0, s0; fmov s0, w6` in the object). `samecode.py` compares code before
  optimisation, and ASan builds do not optimise, so neither saw it; the replay suite
  did. Found by putting main's one-function files back for that source alone, then
  `#pragma clang optimize off` on one function at a time. Nine calls in four sources
  had the shape (also fn_80033888 from fn_80037AF0, fn_800BE54C from fn_800B96D8,
  fn_800BE6EC and fn_800BF9A0, fn_800B2EEC from `blend` in effect_mesh.c); each now calls
  its function directly in the definition's order, which loads the same registers as
  before. `tools/port/callcheck.py check` (in `tools/checks.sh`) fails on the shape.
  The other calls that disagree with a definition in their source (474) differ in size
  or count, which the optimiser leaves alone; they still depend on separate float and
  integer registers, which the Windows x64 convention does not have, so they need
  settling before a Windows build runs.
- **x86-64 and clang 18 on the Steam Deck: a declaration in the same file is enough for
  the optimiser to rewrite a cast call; bisect sources at -O0 to find one.** Symptom
  (2026-11-25, Endymion on an OLED Deck, `linux-x64-steamdeck` at c58a502): sailing in the
  Delphinus the sky was saturated blue with purple blotches and the ship a flat teal
  silhouette; the camp menu's status page drew every label but none of the right-hand
  numbers (Attack, Defense, Will, MagDef, Gold, Time, Spirit); the sea chart's side panel
  likewise. The game's own `--capture` frames showed it, so not presentation, and the Mac
  build of the same commit drew correctly. Cause: two calls through a cast to a function
  the file *declares* in another order. `fade_layer_apply_fog` (fog_fade.c) called
  GXSetFog (`fn_802517A8`) as `((void (*)(s32, Fn800D2140Color, f32, f32, f32,
  f32))fn_802517A8)(4, color, ...)` while the file declares `fn_802517A8(s32, f32, f32,
  f32, f32, GXColor)`; `menu_draw_digit_glyph` (field_menu_nodes.c) called
  `sprite_group_emit_menu` cast as `(void *, u32, u32, f32 x4)` while the file declared it
  `(void *, f32 x4, u32, u32)`. Clang 18 (the Ubuntu 22.04 toolchain the Linux download
  is built with) turns such a call into one of the declared type and converts each
  argument by position, so the fog colour's bits became the start depth and the digits'
  depth went to their colour; the Mac's Apple clang leaves the call as written, where
  floats and integers still find their registers by class. Not the GPU: fresh pipeline
  caches, `ACO_DEBUG=noopt`, `RADV_DEBUG=nohiz,nodcc,nofastclears` and OpenGL on another
  Mesa all drew it the same. Not x86 instructions: a build without `-march=x86-64-v3`
  was as wrong. A `-O0` build was right, and so was one with only the game's 608 sources
  at `-O0`; halving that list (sources at `-O0` by `set_source_files_properties`) found
  each symptom in one file in nine builds of about two minutes on the Deck. Clang 18's
  IR of `menu_draw_digit_glyph` then showed `call @sprite_group_emit_menu(ptr, float 0.0,
  float 0.0, float %depth, float %angle, i32 %rgb_bits, i32 %rgb_bits)`. Forty calls
  (eleven callers) in nine sources had the shape; each now calls its function directly in
  the definition's order, the declarations in fog_fade.c, field_menu_nodes.c, node_sequence_panel.c,
  script_messages.c, script_transitions.c and shop_exchange.c say the definition's
  parameters, and `callcheck.py` compares a cast call with a declaration as well as a
  definition. Run the checks with the compiler the release is built with: the Mac's
  compiler hid this one.
- **x86-64 converts out-of-range floats differently from the Gekko and arm64; route
  values that can be out of range through `float_convert.h`.** CodeWarrior converts a
  float to `s32` with `fctiwz` (toward zero, saturating) and to `u32` by calling
  `__cvt_fp2unsigned` (negatives give 0). C leaves both undefined out of range; arm64
  happens to agree with the Gekko, x86-64 gives 0x80000000 for any out-of-range signed
  conversion and wraps a negative unsigned one. A build with
  `-DSKIES_SANITIZE=float-cast-overflow` running the replay suite found the one every
  session reaches: field script operands that evaluate to the FLT_MAX "none" sentinel
  (`script_cmd_print_mes`, `script_cmd_message_payload`) became 0x80000000 on the Deck
  instead of 0x7FFFFFFF. Every integer cast of `script_eval_expression`'s result now goes
  through `ppc_fctiwz`, and the evaluator's unsigned compares through `ppc_fp2unsigned`;
  `tools/port/floatcast.py` (in tools/checks.sh) fails on a float-to-u32 conversion
  elsewhere unless config/float_casts.json says why its value is never negative.
  Narrower types convert through a 32-bit signed integer on both hosts, as on the Gekko.
  The same Deck replay (s35) drew a random number every frame from frame 1688, where
  the Mac held its state, just after a dialogue. With these conversions and the cast
  calls above fixed (0a54b85), the Deck's and the Mac's RNG traces of s35 are
  byte-identical for 10,000 frames (2026-11-26).

- **When the image tool's safety filter refuses a face, try the prompt without the
  character's name before blaming the picture.** `mouths.py` refused Mao's only face,
  `tc901210`, on 2026-11-15 ("Image generation was rejected by the image tool's safety
  system"), while his twin Jao's `tc901110`, nearly the same picture with the same prompt
  but another name, painted first time. Endymion suspected the name. On 2026-11-17 the same
  face labelled "Jao's twin brother" painted on the first try in 87 seconds and passed
  the check. `mouths.py` now retries a filtered face once with "this character" in place
  of the name.
- **A texture that is half of a picture must be upscaled with the other half beside it, not
  its own far edge.** On 2026-11-23, with `hd-pack-play-3`, the title screen showed a thin
  light vertical line down the sky and clouds at the middle of the screen (x 1281 of 2560 at
  16:9, the same at 4:3); without `--textures` and in Dolphin there was none. A test pack
  tinting each 256x256 texture the title binds showed the sky is two textures side by side,
  `title/title0.mld` ts900113 (left) and ts900114 (right), joined at the screen's centre;
  the other skies of the title's day cycle are built the same way (ts900111/112,
  ts900109/110, ts900141/142). In the disc's texels the left half's right edge continues
  into the right half's left edge (mean difference 1.3 levels, against 0.95 between
  neighbouring columns) and not into its own left edge (23.8). `repaint.py` padded every
  texture with its own wrapped edges before Real-ESRGAN, so each half's 4x edge was pulled
  toward its own far side: the two edges differed by 8.7 levels (5 to 10 for the other
  pairs, four of which were Codex repaints that redrew their edges on their own). Fix:
  `repaint.py` pads an edge with the texture that continues it (else wraps a tiling edge,
  else mirrors), blends a repaint into that upscale over the last 8 texels toward a shared
  edge, and `repaint.py seams` redoes an existing pack's joins; on the title pairs the
  4x joins went from 5.1–10.2 levels to 0.9–1.7, and the line is gone in every phase of
  the cycle (at sunset the repaints had drawn different clouds either side of it). The
  first test of a join, edges within three typical steps of each other, matched 5,642 of
  the pack's textures, the worst with 4x edges 100 levels apart: black borders and cut-outs,
  and a smooth texture beside a noisy one whose step set the limit. It now takes the
  smoother texture's step, an edge whose middle half of values spans 4 levels or more, and
  edges that rise and fall together (correlation 0.9).
- **A test for a pair must give the same answer from either side, or only one half is fixed.**
  On 2026-11-23, checking the 26 worst joins of that scan (by how far apart the pack's two 4x
  edges were) at texture level, 20 were real halves of one picture that `seams` closed (curtains
  in a034ac, flags in a035a, planks in a033a, the dragon relief in b08, skies, water), 3 were
  false matches and 3 got partly or no better. The false ones were all `tm001004`, the atlas of
  a party member (`bchara/ma001.mld`, and 233 field files), matched to a different texture in
  each of three files (tc910808, tc080901, t1700t19): its edge is opaque black where theirs is an
  empty cut-out, and colour times alpha made both black (mean alpha difference 127 along the edge,
  0 for every real join). Of the others, `a017ej10` tt34a274 got worse (4x edges 68 levels apart,
  then 100): it was padded with tt34a272, but tt34a272's bottom edge is flat (its middle half
  spans 0.7 levels), so the flatness test, made on the asking edge only, refused the reverse; the
  line itself is a dark border the repaint drew on tt34a272. a107d td07d033/td07d045 was the same.
  A tint pack (each joined texture one flat colour) then showed where joins are drawn from the
  story saves, and that Vyse's belt and boots are one: his atlas tm000007 (243 model files)
  matched an NPC's cloth in a013bf24 on every test, edges and cut-outs alike. Fix: the flatness
  test covers both edges, the cut-outs must agree (alpha difference 8 or less), and a texture in
  more than 100 model files (46 of them, all party atlases, faces and mouths) is never joined.
  A first version also kept a join only when each texture was the other's best continuation;
  that dropped real joins (a033a's planks, a122a, a130c), because interchangeable tiles continue
  several neighbours and the best one need not be the one beside it, so it was taken out before
  the pack was rebuilt. The scan went from 718 textures in 476 pairs to 703 in 459. In game, the
  Moonstone Mountain wall (a111a td11a000/td11a001, save 12) showed the pack's seam as a thin
  light line, gone with `seams`. The texture-level sheet (originals, pack and fixed pack side by
  side at the join) found most of this in a minute; its first version turned top and bottom
  joins the wrong way, which made every vertical join look false until a crop was checked
  against the original.

- **A merged type must keep the names it already has, and the size its views had.**
  Extending the field actor's type from 219 more views (2026-12-11), a new member at
  +0x100 was named `resource`, the name the header already gave +0x1BC; the old member
  became `resource_`, and three functions that said `->resource`
  (player_collision_list_touches, trigger_object_step, landing_spot_find) compiled and
  read +0x100. In the pass before, a type built only from the members in use came out
  smaller than its views, and eight functions that step a pointer or copy the record
  changed (controller_choose_active_pad stepped 11 bytes instead of 12). Both built
  cleanly; `samecode.py --asm` showed them (`movl 444(%rax)` against `movl 256(%rax)`).
  Take the snapshot with `--keep-ir` so `compare --diff @fn` can show the line.

## Build, CI and generated files

- **A port that builds for a platform hasn't run there until it has run on a device.**
  Android had a preset, an APK and a CI job since milestone 2, but the first install
  (Odin 2 Portal, 2026-11-23) met three API-level libc gaps in the release build, a
  disc picker whose `content://` answers the disc reader can't open, a private pref
  folder adb can't reach, a launcher that ignored taps (aurora drops SDL's touch-to-mouse
  events) and drew at half size, and a window under the system bars. The game itself
  booted to the title at 30 fps first time ([case](lessons/android-bring-up.md)).
- **Keep a hazard's warning empty, so a new hit shows.** The game sources build with
  every warning off but the four that flag a cast between a pointer and a narrower
  integer; on 2026-11-15 they fired at 166 places, so nobody read them. Read site by
  site, eight were real (seven strip drawers in engine/render and `fn_80150B24`, the
  ship battle camera's follow-up flag, now a guest address), and the rest carry a number
  through a pointer type, share one zero between a pointer and an integer, test
  alignment bits, or build addresses only the DSP or ARAM read. Those now cast through
  `__UINTPTR_TYPE__`/`__INTPTR_TYPE__` (`samecode.py --asm`: no code changed) and
  `hw_dspctrl.c` turns the four off for itself, so the list is empty and the next cast
  stands out ([case](lessons/pointer-narrowing-triage.md)).
- **Platform builds rot quietly while pull requests run only the configuration checks.**
  No Build run for five days (2 to 7 October), then all three platforms failed at once:
  the memory-card code's POSIX `mkdir` on Windows, the runner's move to NDK 30 rejecting
  cc-rs's unversioned target triple on Android, and a stale `docs/inventory` on Linux.
  Run the Build workflow by hand after a feature that adds platform code (files, paths,
  threads, audio output), not only at milestone ends.
- **Anything a generator reads from the host leaks into its output; a Mac-generated file
  is unverified until Linux agrees.** After PR #7 merged, main's configuration check
  failed (PR #8): macOS's `stdio.h` spells out `restrict` on `sprintf` where glibc hides
  it, and `datalayout.py` wrote anonymous struct names containing the checkout path.
  `bridge.py` strips `restrict` and `datalayout.py` strips checkout paths.
- **Never let a generator's output depend on an unordered input; sort it and test by
  shuffling.** PR #11's check called `retail_data.json` stale with only type names
  changed (commit 9dfc0ca): ties went to the first unit in `compile_commands.json`
  order, which differs between hosts. Units are now sorted by path.
- **Check units with `--target=x86_64-pc-windows-msvc` locally before spending Windows
  CI minutes.** clang for Windows emits a plain `inline` definition as a COMDAT, which
  lld-link saw as a duplicate, and 31 units typedef their own 32-bit `size_t`, which
  clang predeclares as 64-bit there; transforms make such definitions `static inline`
  and rename the typedef `skies_size_t` (commits 06b22dd, c7b423c).
- **Link-time generators must know which undefined symbols belong to the host, and each
  compiler adds calls of its own.** linkgen read the runtime's objects like game units
  and stubbed SDL functions, colliding with SDL; Apple's clang lowers a zeroing `memset`
  to `bzero`; Apple's linker could not resolve `.set` aliases into a zerofill section
  (commits c970325, 87978dd). Runtime objects only add the game symbols they reference,
  `bzero` is a host C function, and the retail image is emitted as assembly with labels
  (`.alt_entry` on Mach-O).
- **Translate CodeWarrior's layout pragmas.** An untranslated `#pragma pack(push)`/`pop`
  let a header's `pack(4)` leak into the rest of the unit, so MusyX structs differed
  between units (commit 5c3d3aa).
- **Selecting a static function as a retail symbol gives the symbol internal linkage.**
  `synthmacros.c` defines `macHandleActive` static, so the unit selecting it as
  `fn_80276E70` left callers trapping; the static copy gets a private name and an
  external forwarder (commit ec3fe90).
- **Sanitizer builds against prebuilt C++ libraries can mismatch their ABI.** ASan runs
  crashed in abseil: under a sanitizer abseil's headers change its hash table layout,
  which Homebrew's prebuilt abseil lacks. `NDEBUG_SANITIZER` keeps the prebuilt layout
  (commit e1d3a24).
- **macOS CI minutes bill at ten times Linux in a private repo**, about half of each
  full run, which is why pull requests run only the configuration checks.
- **A new GitHub ruleset's enforcement defaults to disabled, and a rule requiring checks
  that no longer run blocks merging.**
