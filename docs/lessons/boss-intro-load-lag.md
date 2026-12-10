# The Antonio intro runs 3 frames late: load turnaround under `--fast`

**Rule:** under `--fast` the game's own frame work takes no virtual time, so a disc read
that completes inside a field is seen by the loader one frame later than in Dolphin.
Before tuning the drive model (decision 0015), trace both ends of every read in both,
frame-exact, and compare the *turnaround* (completion to next request), not only the
read latency.

## Symptom

On `tools/routes/opening-antonio-battle.txt` with its cheat, `--fast`, the Antonio
battle is seeded at the same frame in both (28429 in the port, 28430 in Dolphin after a
`load_state`), but the intro's frame copies start at 28598 in the port against 28595 in
Dolphin. The command-menu camera fly-in (fn_800125A8) then misses the A held at 28588
and does not snap.

## How it was found

1. Port: lldb with a Python callback on `fn_8023AB88` (DVDReadAsyncPrio: length w2,
   offset w3) and on `deliver_read` (its completion), logging `frames_presented`
   between 28380 and 28700.
2. Dolphin, first attempt: log-only breakpoints (`log_on_hit`) on 0x8023AB88 and
   0x8023AC48, with the driver writing the log file's size after each frame to map
   lines to frames. **Misleading:** Dolphin buffers its log, so whole 1.2 MiB file loads
   seemed to finish within one frame. Discarded.
3. Dolphin, second attempt: `break_on_hit` breakpoints on the same two addresses; the
   driver pauses on each hit, logs `frame_count` and r5/r6, steps one instruction and
   resumes. Frame-exact.

## Evidence

Requests and completions, Dolphin frame / port frame (Dolphin is +1 or +2 early on
from the load):

| step | Dolphin | port | port - Dolphin |
| --- | --- | --- | --- |
| header read, file 3 | 28436 -> done 28438 | 28434 -> done 28436 | -2 |
| its body read | 28439 | 28437 | -2 |
| header read, file 6 | 28501 -> done 28501 | 28500 -> done 28500 | -1 |
| body read | 28501 | 28501 | 0 |
| header read, file 8 | 28513 -> done 28515 | 28514 -> done 28515 | +1 |
| body read | **28515** | **28517** | +2 |
| header read, file 9 | 28525 -> done 28525 | 28526 -> done 28526 | +1 |
| body read | **28525** | **28527** | +2 |
| header read, file 10 | 28533 -> done 28535 | 28535 -> done 28537 | +2 |
| body read | **28535** | **28538** | +3 |
| next file | 28543 | 28546 | +3 |

The latencies agree within a frame. What differs is the turnaround: Dolphin asks for
the body in the frame the header completes; the port asks 1 or 2 frames later. Five
header/body pairs between 28500 and 28546 accumulate the 3-4 frames, and the intro's
copies start 3 frames late. The streamed reads at a fixed cadence (0x3140 bytes every
30 frames from 28548) agree within a frame throughout, so the drive itself is not slow.

## Cause

`--fast` runs the game's frame logic in zero virtual time at the start of a field,
then waits for the retrace; a completion booked for later in the field is delivered
while the game waits, and the loader sees it at its next frame's poll. In Dolphin the
frame's work takes real CPU time across the field, so a completion due a few
milliseconds in lands before the loader's poll later in the same frame.

## Fix

Not fixed. The fix is to model the game's CPU time per frame under `--fast` (or to
deliver completions due within the frame's expected work before the loader polls),
which changes decision 0015's model and needs its own decision. After the battle the
post-battle scenes run a steady 21 frames ahead of Dolphin's labels (20 from an A press
landing a period earlier, plus 1), which is consistent with this.

## Milestone 3: a frame-work budget changes nothing here

Re-measured on main after decision 0014's first PRs, with `--trace-dvd` (each read's
request and completion by presented frame) against milestone 2's frame-exact Dolphin
trace, seeds matched at 28430. Header request and body request frames, port minus
Dolphin:

| file body | header | body |
| --- | --- | --- |
| 0xEDE0 | -2 | -2 |
| 0x9740 | -3 | -2 |
| 0x2640 | -2 | -2 |
| 0x0C20 | -2 | -3 |
| 0x4640 | -3 | -2 |
| 0x2BA0 | -3 | -2 |
| 0x4000 | -2 | -1 |
| 0x29C0 | -1 | 0 |
| 0x20000 | 0 | 0 |
| 0x0100 | 0 | +1 |
| 0x4460 | +1 | +2 |

The port now starts these loads 2 to 3 frames *ahead* of Dolphin and drifts to 2 behind
by the last one, so the turnaround is not the whole story. The fix proposed above was
tried: under `--fast`, deliver at the start of each frame the reads that end within a
budget of the frame's work. Applied from frame 28400 (so earlier scenes stay put), budgets
of a quarter, a half, three quarters and one whole field changed not one request frame:
every completion here already arrives before the frame that reads it. Applied from frame
0, a budget of half a field or more moves loads in the opening, the scenes shift, and the
route's presses no longer reach the battle. Both ends point at frame pacing instead: in
Dolphin a frame that decompresses an AKLZ chunk (`fn_801C6F1C`) stretches to three
fields, and the port gives that work no time at all. A model would charge virtual time
for the decoding (per byte, deterministic), and every route would then need comparing
with Dolphin again. Not done; the remaining difference is 2 frames at the intro.
