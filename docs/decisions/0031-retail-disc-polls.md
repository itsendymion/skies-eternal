# 0031: A disc poll moves the --fast clock only when it spins, opt-in for now

Status: accepted (2026-11-20)

Under `--fast` the game's work takes no virtual time, and decision 0015's drive model
moved the clock on whenever the game asked the drive about a read still in flight
(`DVDGetDriveStatus`, `DVDGetCommandBlockStatus`), so a loader's busy-wait could end. But
the game also asks without waiting: twice a frame from the main loop, and every 5 ms from
MusyX's stream callback inside the AI interrupt. While a streamed song's refill was in
flight, those questions ran the clock past the field the frame had reached, so the tick
took 3 to 13 fields instead of 2. `--pace` showed each as a hitch, once a second, and
Endymion saw it as an uneven staff roll in session 44. Dolphin plays those ticks in two
fields (docs/lessons/stream-refill-judder.md).

**Decision:**

1. **`--retail-disc-polls`** makes a poll move the clock only when it is a spin: the same
   call site polling again at the same virtual time, and never inside an interrupt
   handler (`wait_busy`, src/sdk/dvd.c). A first poll costs nothing, as on the console.
2. **Opt-in for now; the default stays the old timing** (Endymion, 2026-11-20). The new
   rule moves loads by a frame or two from the boot load on (frame 371), so every
   recording made without it replays differently: on the replay suite all four sessions
   part at frame 371, the opening route loses its Antonio battle and s35 its ship
   battle. Without the flag the port times polls exactly as before, and the suite passes
   against main.
3. **Play sessions use it.** `tools/run/play.sh` passes the flag and writes it into the
   session's `argsN.txt`, so a session from now on plays without the judder and replays
   with `$(cat argsN.txt)` as before.
4. **It becomes the default once the playthrough recordings and soaks are finished**
   (Endymion, 2026-11-20). At that point the replay suite and the soak routes are
   re-recorded under the new timing, and the old timing stays behind an option so older
   pads still replay.
