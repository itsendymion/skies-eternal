# The waypoint pilot on session 35 (2026-12-07)

The first run of the route pilot (docs/routes.md) over a whole recorded session: session
35, from the title to the first ship battle (frame 29,644), through the Dark Rift. Each
failure, its cause and its fix, in the order they came. Linked from
[lessons-learned.md](../lessons-learned.md) ("A tool that reads the game's state at the
frame boundary...").


## Step A: replay events (events35.txt)
- Replay positions match pos35.txt to frame 30,200 (compared 20,476 frames, no divergence;
  extract.py later finds the first parting at 30,649).
- 442 lines: 39 entry, 2 ask/answer (19977/20007 and 21248/21288), battle at 12066 (mode 7
  at 12114), map 524 at 29644 (digest 3bdba6ae). Flags: 204 lines, busiest bit 0x43f (61
  toggles); not spammy. No events.c change needed.

## Step B: route (s35.route)
1. Entry 4604 (deck boss, A at 12065) missing from the route: the battle loads 50 frames
   after the entry with control still free, and extract.py only looked for an entry within
   5 frames of control going. Fixed in extract.py (stretch ends at the entry before a
   script battle request).

## Step C: the gate
1. gate1: FAILED at line 7 (map 99 i) at 12370, map 297. The title clip ended at 368 (the
   first mode 6 frame, which is the title's attract demo on map 299); the session pressed
   Start at 458 to return to the title and loaded at 811. Fixed in extract.py: the clip
   ends where the field last began before the first 30 frames of free control (clip 0 810).
2. gate2: FAILED at line 73 (map 122 a) at 13634: the pilot landed at the Dark Rift (A at
   1633), Vyse's first page waited for A forever. lbl_80346E60 (the window's block) is
   cleared by message_window_draw every frame, so at the frame boundary the pilot's page
   and choice reflexes (and events' page/choice lines) always saw NULL. Fixed: the task
   step also keeps the block in skies_events_window_block; events.c and pilot.c read it
   via skies_events_window(). Also: --capture-dir alone now sets the failure capture's dir.
3. gate3: FAILED at line 82 (walk) at 2684 in map 122 a: the Dark Rift is flown in the
   Delphinus (route 122 is not the world map's 0x63), so the route walked the ship with no
   altitude and it stuck where the session dived (L) at ~1857. Fixed: player_ship_task
   publishes the ship actor (skies_events_ship), events log "player ship|foot", extract
   flies (sail/land) whenever the player is the ship, pilot's exit/reach/back-off fly too.
4. gate4: FAILED at line 188 (sail) at 6740: within the point's radius but 5 units above
   its altitude, and the Rift's ship changes altitude only while flying on, so hovering with
   L held never got there. Fixed: a sail point reached in x/z whose altitude stops
   improving for 30 frames is done (logged).
5. gate5: got to the Black Moon Stone (land 4544 done at 10183; session 9197) and FAILED at
   50185 (no free control for 40000 frames): the discovery card (script_cmd_hakken) waits
   for A outside the dialog window. Fixed: the card's press test calls
   skies_event_wait_press (a "wait press" line), and the pilot pulses A while it waits.
6. gate6: FAILED at line 614 (sail) at 19607: the Rift's passage at 14425 warps the ship
   inside route 122 a (jump), and the route had only sail points across it: the last was
   reached at 40 units, short of the passage, and the next was on the far side. Fixed:
   extract writes an exit at the last place before each jump; an exit is done on a jump.
7. gate7: FAILED at line 529 (land 4604, the deck boss) at 13044: A pressed 19.7 units
   from the session's spot started nothing (land radius 20). Fixed: a land retries at half
   the radius, twice. (gate6 got there differently.)
8. gate8: reached frame 23489 (Rift passages, boss battle, back out) then FAILED at line
   937 (map 122 b) at 35490: the Delphinus landing (entry 4000, A at 18428) was 35 frames
   before the game took control, outside extract's 5-frame window, so no land was written.
   Fixed: an A-started entry up to 60 frames before control goes ends the stretch. This
   also turned 6001 (leaving the Rift, A at 14876) and the second 4000 landing into lands.
9. gate9: reached frame 40069 (the Delphinus visits and choices done, back in the Rift) and
   FAILED at line 1315 (sail) at 41871: the ship, 24 units under the previous point's
   altitude (accepted by the altitude stall rule), was blocked under a rock and could not
   climb (the Rift's ship changes altitude only while it moves). Fixed: a point 8+ units
   off the altitude, reached in x/z or blocked short, makes the ship circle with R/L to it.
   Also: both choose goals were logged "unused" (the entry left a free frame before its
   dialog) and the fallback answered 0; a choose now waits 60 free frames.
10. gate10: circling fixed the climbs (three circles of 280-375 units after the boss), then
    FAILED at line 662 (land 6001) at 19397: the Rift's way out is a fly-in volume the
    session pressed A while passing through; A in place never starts it. Fixed: land creeps
    forward while pressing A on alternate tries (r20 in place, r10 creep, r5, r5 creep).

## The gate: PASSED (gate11)
- `stop shipbattle` reached, exit 0, at frame 42,972 (recording: 29,644).
- Story digest at map 524 (route word 524): 3bdba6ae, equal to the replay's (events35.txt).
- Both choices answered by their choose lines (0 at 27907 and 29896).
- The extra frames: circles to altitude in the Rift (8 circles), land retries (6001,
  4000 coming closer), the boss battle and results at the pilot's A cadence.

## Step D
- d1 (--quick-doors --quick-ladders): PASSED, stop at 42,972, digest 3bdba6ae. The same
  frame as the gate: the options log their entries (skies::quick: M04022 x2, M04000, all
  "exit message"/"exit" kinds they leave alone) but this route has no door or ladder they
  speed (the Rift is flown; the Delphinus visits are a room and its dialog).
- d2 (SKIES_FAST_FORWARD=4@0-200000, fast-forward held at 4x the whole run): PASSED, stop at
  42,985, digest 3bdba6ae.
- d3 (random battles on): FAILED at line 107 (sail) at 5516: a random battle at 2945-5372
  interrupted a sail and fly_toward's 1800-frame no-progress clock counts battle frames, so
  it failed 7 frames after control came back. Fixed: a new leg when free control returns
  after a battle or 300+ held frames. Rerun: d3-enc2; gate rerun on the final build: gate12.
- gate12 (final pilot, before the digest change): PASSED, stop at 43,039, digest 3bdba6ae;
  every goal's digest equals gate11's (1,422 goals), as do d1's and d2's.
- d3-enc3 (random battles on, --frames 200000): reached stop shipbattle at 111,882 after 26
  battles, exit 0, but digest 9da01bee, not 3bdba6ae. The flags at the map line differ in
  one bit: 0x716 is set in the encounters run. 0x716 is set (with +0x450, -0x740) as the
  field comes back after some battles (the replay: after the deck boss at 12800; this run:
  after 3 of its 26 random battles) and cleared when the Rift is entered; here a random
  battle came after the last entry. Battle aftermath, not story.
- The digest now leaves out flag 0x401 (the random-battles-off bit --no-encounters sets
  again after every map load): it was clear at the ship battle's map line either way, but
  it made every mid-route goal digest differ between runs with and without encounters.
  Final build: replay2 3bdba6ae at 29,644; gate13 3bdba6ae at 43,039; d3-enc4 9da01bee at
  111,882 (only 0x716 differs); 380 of 1,422 goal digests equal gate13's (the rest after
  the first battle that set 0x716).
- The digest now also leaves out 0x716 (`digest_left_out` in events.c). On 87003a2
  (2026-12-07): replay 3bdba6ae at 29,644; gate 3bdba6ae at 43,039; random battles on
  (26 battles) 3bdba6ae at 111,882. 1,384 of 1,422 goal digests equal the gate's; the
  rest are goals that finish within a frame of an entry's flag or within 23 frames of a
  battle handing control back (0x43f held set and 0x740 clear for about 38 frames, then
  cleared, set and 0x742 pulsed), and each stretch agrees again a few goals later.
- The route log's digest is now taken once control has been free for 45 frames in a row
  after the goal ended, or as the next script entry starts (before it runs), and the
  digest also leaves out 0x742. Gate against random battles on dcb15b9 (2026-12-08):
  1,419 of 1,422 goal digests equal (1,410 with 45 free frames not in a row and no entry
  write; 1,384 taken at once). Goals 607 and 608 differed only in 0x742, a pulse of 2 to 14 frames each time the game
  hands control back and sets 0x740 (7 times in the gate run, 32 with battles), now left out.
  Goal 523 (a sail after the landing on the deck boss) still differs: the gate run ended
  it 31 frames after the boss's entry and its digest was taken after the next goal's
  story flags; the random-battles run ended it on the entry's own frame.
