# Fast-forward and battle speed

Two options that play the game faster than the console does without speeding up its
sound. Both are off by default; with neither, nothing changes.

| Flag | Launcher (Gameplay) | What it does |
| --- | --- | --- |
| `--fast-forward <2\|3\|4>` | Fast-forward while held | While L1 (LB) on a controller or Tab on the keyboard is held, the game runs that many times as fast, anywhere: battles, cutscenes, walking, sailing, ship battles. Let go and it is back to the console's speed at once. |
| `--battle-speed <2\|3\|4>` | Battle speed | Battles and ship battles run that many times as fast. Clicking the right stick, or the `` ` `` key, turns it off and on during play. |

Holding the button during a battle with a battle speed set runs at the faster of the two.
A small `>> 3x` shows in the top-right corner while the game runs fast, and
"Battle speed off" or "Battle speed 3x" for two seconds after the toggle.

The hold is the main mode because a standing speed-up makes some players feel sick
(Endymion, 2026-11-26): it is there for the stretch you want to get through and gone when
you let go.

`src/features/fastforward/fast_forward.cpp` reads the buttons and sets the speed;
`skies_game_speed` (src/host/vi.c) and `skies_ai_speed` (src/host/audio.c) do the rest.

## How it works

The game's ticks are its own: each one runs the console's code, as at normal speed. Only
the time between ticks shrinks, except where the game waits on its sound (below), which
keeps real time and so takes fewer ticks.

- **The ticks.** The port's field clock, which stands in for the console's retrace
  (src/host/vi.c), runs `speed` times as fast, so the game's main loop, which waits for
  every other field, gets its ticks `speed` times as often. Under `--fast --pace` (play.sh's
  mode) the virtual clock is held to `speed` times real time instead, as `--quick-doors`
  holds it to twice real time. The virtual clock's fields per tick, and so everything the
  game reads from it, are unchanged.
- **The pictures.** A tick is still drawn, and its copies to textures still happen, but it
  is shown only when a picture is due at the rate pictures are shown without the option
  (30 a second, or `--fps`'s rate): the others are submitted and never presented, so the
  presents never wait for the display. With `--fps` or `--fps-lead`, ticks are shown as
  they are while the game runs fast (there is less than a picture's time between them).
- **The sound.** MusyX makes a sound frame every 5 ms of the AI clock (src/host/audio.c),
  not every tick. Without `--fast` that clock is the host's, which the option never
  touches. Under `--fast` it is the virtual clock, so while the game runs fast the AI's
  buffers end on the virtual clock divided by the speed: still 200 sound frames a second
  of real time. So:
  - **the music** keeps its tempo and pitch: its sequencer steps on sound frames;
  - **sound effects and voices** start on the tick that starts them, as always, so they
    come sooner in real time, but each plays at its own pitch and length: at 4x they
    overlap more, and a shout can still be sounding when the next attack lands;
  - **anything the game waits on the sound for** takes its real length, so that stretch
    is not sped up, and it ends some ticks sooner than at the console's speed. From then on
    the game is a few ticks ahead of where a normal-speed run would be: random draws come
    on other ticks and the battle goes another way, as it would with the player pressing a
    button a moment earlier. Nothing about it is wrong, but a session played at 1x and
    replayed with fast-forward forced on does not stay in step (below). The one met so
    far is a battle's voice stream: a "STREAM SET" battle command
    (battle_command_stream_set_task, src/game/battle/command_fades.c) starts a voice and
    holds the battle's script, polling sound_handle_is_playing each tick, until it ends. In
    the s35 deck boss's opening exchange that voice lasts one second: 30 ticks at 1x, 123
    at 4x, so those lines play at their own pace however fast the rest goes.

  Nothing is pitched up, unlike `--quick-doors`, which plays its frames and their sound
  faster together.
- **A host that can't keep up.** Without `--fast`, the game simply runs as fast as the host
  can and the sound is unaffected. Under `--fast --pace` the sound's clock is the game's, so
  a host running the game slower than asked would starve the sound card: once the game falls
  100 ms behind real time, the speed steps down one (logged) until the button is let go or
  the battle ends.

## Replays

Under `--fast` a change of speed changes how many sound frames the game makes each tick,
and so the game's state where it waits on the sound.
`--record-pad` writes each change as a comment line, `# fast-forward FRAME SPEED`, and
`--replay-pad` plays those back while the replay runs, so a session someone fast-forwarded
through replays the same, paced or not. While a replay plays, the buttons do nothing; once
the host's controller takes over, they work again. Tools that read pad files skip `#` lines.

`SKIES_FAST_FORWARD=<speed>@<from>-<to>[,...]` sets the speed over those presented frames,
as if the button were held, for unattended tests.

## Buttons

L1/LB and the right stick's click are buttons none of the GameCube controller's are mapped
to on a standard controller, a PlayStation or Xbox pad, a Switch Pro Controller or a Steam
Deck. The port reads them only on a controller whose mapping leaves them free, so a
remapped one is never read twice; a GameCube controller (through an adapter, or the Switch
Online one) has no free button and gets no hold. Tab and `` ` `` are read unless the
player's own keyboard bindings use them. None of these collides with L + R + Z (save
anywhere) or L + R + Start (the cheats menu).

## What it was tested on (Mac, 2026-11-26)

- **Off changes nothing.** The replay suite's `opening`, `s35-sail` and `shop` with the
  option built in and unused against main (87b4829): RNG traces and card files identical,
  captures identical but for GPU noise at s35-sail 18000.
- **Fast-forward moves the game where it waits on the sound.** `s35-sail` with
  `SKIES_FAST_FORWARD=4@15308-16808` (its random battle): the RNG trace was identical
  through the whole battle and parted at 16737, just before the return to the field, the
  4x run reaching the states one tick early. The s35 deck boss at `4@12114-14000` parted at
  12700, and pad35's later presses then landed elsewhere (a card file and the captures from
  16100 differ). Up to 12700 the frames were pixel-identical (captures 12130 to 12680).
  The cause, traced with the function trace build over frames 12560 to 12760: the voice
  stream above, started at 12618, ended at 12648 at 1x and 12741 at 4x, so the recording's
  A press at 12696 came while the 4x run's script still waited, and was ignored.
- **A fast-forwarded session replays exactly.** s35 under `--fast` to 17000 with
  `SKIES_FAST_FORWARD=4@12114-14000` and `--record-pad`: the recording held
  `# fast-forward 12114 4` and `# fast-forward 14000 1`. Replayed with no variable set, the
  RNG trace was byte-identical over all 17,000 frames, as were the captures at 12500, 14500
  and 16500 and the card files.
- **Speed, paced.** s35 with `--fast --pace-from 12000 --frames 13300`, windowed: frames
  12114 to 13300 took 10.2 s at 4x (3.9x of the 40.8 s at 1x), with no step-down, no
  drop and no dry output (`SKIES_AUDIO_TRACE`).
- **Speed, host clock.** No `--fast`, an empty card to the title: frames 300 to 1500 at 4x
  in 10.8 s; the whole 1,800 frames in 34.2 s against 64.0 s. The same with `--fps 120`
  (34.1 s) and `--fps-lead 120` (34.4 s). No drop or dry output in any. The title's
  stream played through without a gap, its envelope matching the 1x run's value for
  value, and the title showed the same intro in the same order (about 100 ticks later at
  4x, since its OSGetTime waits are wall time there and so cost more ticks).
- **The music's tempo and pitch.** `--sound-test` dumps under `--fast`, 20 s, at 1x and
  with `4@0-9000`: the m02 stream's six strongest spectral peaks identical (247.8 to
  886.3 Hz), log-spectrum correlation 0.997, the beat 1,255 ms in both; the m0231
  sequence's peaks the same (60, 118, 352, 525 Hz, best frequency ratio 1.00) and its
  envelope correlating at 1.0x (0.64) and at no other rate (0.09 at most at 0.25, 0.5, 2
  and 4x). In a battle the effects come closer together, as they should.
