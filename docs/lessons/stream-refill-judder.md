# The credits judder: a status poll that moved the clock

Endymion's session 44 (2026-11-20) finished the game. In the staff roll the scroll was
uneven about once a second, on a Mac that was nearly idle (the live process used 0 to 6%
CPU; two `sample` captures showed the main thread asleep in `--pace`'s wait almost
the whole time). So it was the timing, not the load.

## Symptom

Under `--fast --pace` (the play flags), a game tick now and then took three to eleven
fields of virtual time instead of two, and `--pace` waited each one out in real time: a
50 to 180 ms frame in a run of 33 ms frames. It happened wherever a disc stream played
(the title music, the voice clips, the ending song), once per buffer refill, about once a
second.

## Cause

Under `--fast` the game's own work takes no virtual time; the clock moves at the
retraces and when the game spins on the disc drive. A spin was recognised by the call
alone: every `DVDGetDriveStatus` or `DVDGetCommandBlockStatus` that found a read in
flight ran the clock on to the read's end or the next field boundary, whichever came
first (`wait_busy`, src/sdk/dvd.c, into `skies_fast_idle`, src/host/vi.c).

Three callers only ask, once:

- `loader_cache_drive_status` and `disc_error_message_for_status`, from the main loop
  (`skies_game_main`) every frame;
- MusyX's stream callback `audio_stream_transfer_callback`, from the AI DMA interrupt every
  5 ms. Inside an interrupt handler no read can complete until it returns.

A streamed song refills one half of its buffer with two 0x3140-byte reads (left and
right) every 30 frames. While those reads were in flight, the first query of a frame ran
the clock to the field boundary the frame was heading for anyway, and the second, finding
that boundary passed but its retrace not yet delivered, ran it to the *next* one. The
stream callback did the same each time `VIWaitForRetrace` reached a boundary and queued the
AI buffers. Each extra field was a real-time wait under `--pace`, and the stream, which
plays at its own rate, also drained faster per tick, so the refills came every 25 to 28
frames instead of 30.

## How it was found

1. `sample` on the live process (read-only; the game kept running): idle, with about 5%
   of samples asleep in `pace_hold` reached from `audio_stream_transfer_callback` →
   `fn_8023CD10` → `wait_busy` → `skies_fast_idle`. Odd for an interrupt handler.
2. The title screen also plays a stream, so it reproduces the judder in 6,000 frames from
   boot: `--fast --mute --trace-frame-time --trace-dvd`, no recording needed.
3. First fix: no clock movement inside an interrupt handler. The 4-to-11-field ticks went,
   but 485 three-field ticks stayed, two or three around every refill.
4. `SKIES_IDLE_TRACE` (added for this; logs every clock move by a disc wait with the
   caller's return addresses) showed the rest: two idles per frame, at phase 0 and at
   phase 16.68 ms, from `loader_cache_drive_status` and `disc_error_message_for_status`
   (`atos` with the slide from `skies_dvd_get_drive_status`).
5. Dolphin, the same scene: a breakpoint on `VIWaitForRetrace` (0x8023E460) reading the
   retrace count (`lbl_80347A64`) at each hit, and one on `DVDReadAsyncPrio` (0x8023AB88)
   to mark the reads.

## Evidence

Title screen, port frames 500 to 6,000 (`--fast`), and Dolphin frames 2,914 to 3,446:

| | ticks over 2 fields | extra fields | refill spacing |
| --- | ---: | ---: | --- |
| before | 248 | 1,296 (one load of 29 among them) | 25 to 28 frames (87 of 192 at 27) |
| no idle in a handler only | 485 | 489 | |
| fixed | 1 (a load, 27 fields, also before) | 25 | 30 frames (171 of 184) |
| Dolphin | 2 (at load bursts, 3 fields) | 2 | 30 frames (13 of 17) |

Around two refills (port 2995 to 3075; Dolphin 2930 to 3010), fields per tick: before,
10.7, 5.4, 6.0 and 4.0 among the 2s; fixed, all 2; Dolphin, all 2.

Session 44 replayed on the build he played (bc1b5630, `--fast`, his flags,
`--trace-frame-time`; positions identical to his `pos44.txt` at 100,000, 150,000 and
184,000): over the staff roll, frames 299,500 to 305,000, 215 ticks took more than two
fields, one every 27 frames or so (300,014, 300,042, 300,069, 300,096, ...), each 3 to 13
fields (mostly 7 or 8: 100 to 145 ms where a tick is 33). That is the once-a-second
judder he saw. The session can't show the fixed credits: with the fix, timing parts
from the old build's at the boot load (frame 371 in every suite session, below), so the
recording's presses land elsewhere long before the ending. The staff roll's song uses
the same stream code as the title screen, where the fixed build and Dolphin agree.

## Fix

`--retail-disc-polls` (decision 0031): `wait_busy` moves the clock only for a spin, the
same call site (the poll's return address) polling again at the same virtual time,
outside an interrupt handler (`skies_interrupt_delivering`). The game's own work takes no
virtual time, so a loop that waits on the drive polls again at the same time and moves
the clock on its second poll; a place that asks once a frame finds the clock moved on by
the frame's retraces. A first poll costs nothing, as on the console.

It is opt-in (Endymion, 2026-11-20), because it changes `--fast` timing wherever a query
used to find a read in flight, from the boot load on. With the rule always on, the
replay suite parted from main at frame 371 in all four sessions: the opening route met a
battle at 19,887 instead of Antonio's at 21,386, s35 lost its ship battle at 29,644, and
s35-sail's battle moved from 15,308 to 15,301. Every recording made before (pads 1 to 44,
the suite, the soaks) would replay elsewhere. With the flag off the port polls exactly as
before: the replay suite against main (bc1b5630) passes, RNG traces, captures and cards the same (s35-sail 18000 within GPU noise), and the title run's disc trace is byte-identical to main's; with the flag on it is byte-identical to the rule-always-on build's. `tools/run/play.sh` passes the flag and writes it into
`argsN.txt`, so play sessions from 45 on have smooth streams and replay as recorded. It
becomes the default when the playthrough recordings and soaks are finished, with the
suite and soak routes re-recorded then and the old timing kept behind an option.

## Not the cause

Present cadence: the game ticks at 29.97 Hz on a 60 or 120 Hz display, which repeats or
drops one picture every 16 seconds or so, not once a second.
