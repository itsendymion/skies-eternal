# The battle music's gap at a battle start (2026-11-17)

## Symptom

Endymion, playing session 37 with `play.sh` (`--fast --pace --dreamcast-music`): a random
battle starts, the battle music begins, then pauses during the transition into the
battle scene and picks up again. He asked for it fixed even if retail did the same.

## Retail doesn't pause

Dolphin's DSP dump across the opening's first battle (the `opening-second-battle` route)
is continuous: from 290 to 320 s, which covers the battle music's start and the battle's
set-up, there is no quiet stretch of 40 ms or more. The port's own `--dump-audio`
(game time, MusyX music) is continuous too, and `tools/audio/compare.py` puts the two
within 0.2 dB in every second from the music's start to the battle. On the console the
music runs from the AI DMA interrupt, whatever the CPU is loading. So the game made
the music right; what was lost was between the port's game-time audio and the sound
card.

## Cause

Under `--fast` the game runs on a virtual clock. A game that waits on the disc moves it
on at host speed (`skies_fast_idle`, from the busy-waits in `src/sdk/dvd.c` and from
`VIGetRetraceCount` polls), and `--pace` used to wait real time out only at the frame's
end (`pace_frame`). The AI buffers come from the virtual clock (`skies_ai_advance`); the
sound card plays them at real time with about 60 ms queued, and `output_play` drops a
buffer that finds 250 ms queued.

The battle transition opens and reads four files inside one frame
(`/battle/epevent.evp`, `/battle/stsicon.mld`, and the enemy set's `.sml` and `.sst`:
12 reads, 607 KB, all through DVDFastOpen, so the trace of DVDOpen by name shows none of
them). In session 37's first random battle (m0458 loaded at frame 1387, the Dreamcast
battle music started at 1395, battle mode 7 at 1434) frame 1436 covered 611.0 ms of
virtual time in 41.7 ms of host time. So:

- the AI buffers for those 611 ms were made almost at once: the queue filled to 250 ms
  and 355 ms of music were dropped;
- the frame's end then slept 592 ms with nothing made, and the card played out its
  queue and starved for about 334 ms: the pause;
- the music resumed 355 ms further into the song.

The opening's first battle is bigger (frame 8903: 810.9 ms virtual in 45 ms host, 787.8 ms
ahead). Field scene loads in the same session do it on a smaller scale (frames 369, 477,
561, 813, 858: 15 to 210 ms dropped, 20 to 240 ms starved), mostly too short to notice.

## How it was found

Reading the code first: the AI clock, the output's queue limits and `--pace` pointed at
either the virtual clock running ahead inside a frame or a host stall (shader compiles in
`settle_pipelines`) leaving it behind. `SKIES_PACE_TRACE` (new) logs whenever `--pace`
finds the virtual clock more than 100 ms ahead or 50 ms behind real time: on the session
37 replay it logged `pace frame 1437 ahead 590.9 ms frame end` and no "behind" line
across either battle, so not a stall. A temporary log in `output_play` (drops, and gaps
between AI buffers with what was still queued) measured the gap on an audible run.

## Fix

`pace_hold` (`src/host/vi.c`): before a disc wait or a retrace poll moves the virtual
clock on inside a frame, `--pace` sleeps until the clock is no more than two fields ahead
of real time. Two fields is more than an ordinary frame gets ahead before its end, so
ordinary frames still do all their waiting at the end, where `--fps` shows its pictures.

On the same replay: frame 1436 now holds 35 times, 500.8 ms in all, and takes 593.5 ms of
host time; the largest lead after boot is 66 ms (at a frame end, a two-tick frame, as
before); no buffer is dropped and the card never starves in the whole run (the longest
wait between buffers 67 ms, with at least 36 ms still queued). The pos, seeds and
`--trace-dvd` files are byte-identical to the build without the hold: where the host
sleeps does not touch the virtual clock, so recordings replay the same.

## Rule

Under `--fast --pace`, real time has to follow the virtual clock everywhere the clock
moves, not only at frame ends: whatever the host plays at real time (sound now, anything
streamed later) is fed by the virtual clock and has only its queue to cover the
difference. A game-time dump can't show this; trace the pace or the output queue.
