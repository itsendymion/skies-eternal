# 0015: Disc reads take the console drive's time

Status: accepted (2026-10-05)

The attract movie stopped on the sky creature, about two minutes in, and never
reached the title screen. The event script waits on a message to an actor
(command 0x1E, fn_802085CC) that the actor only takes while it has a morph target.
In Dolphin the message arrives at frame 3550 and the target is released at 3559
(fn_8015DC8C). In the port the release came first, five frames before the message,
so the message was never taken and the script waited forever.

The order depends on load times. Event scripts request files and wait until they
have loaded (command 0x17, fn_801FF13C), and the attract movie loads each scene while
the previous one plays. Aurora hands the port a file as fast as the host reads it,
while the console's drive takes tens to hundreds of milliseconds, so the port's
scripts ran ahead of the animations they were written against. The field clock and
the audio clock were ruled out: the stall came at the same frame in debug and release
builds and with both clocks tied to the frame. Slowing only the port's reads, to
3 MB/s, let the movie play to the title screen.

**Decision:** a read completes when the console's drive would have finished it, not
when the host has the bytes. `src/sdk/dvd.c` books each read on one drive: it
seeks unless the read continues where the last one ended, then streams at the rate
its constant angular velocity gives at that radius. The completion is queued for
that time (`skies_interrupt_post_at`, `src/host/interrupts.c`) and runs at the
first interrupt delivery after it, as the DVD interrupt would. The drive reports busy
while a booked read is in flight, and a canceled read whose bytes already arrived
ends at once, reported canceled.

The figures are the hardware measurements Dolphin's `DVDMath` uses: a 1459978240-byte
disc on a spiral from 24 mm to 38 mm, 2.1 MiB/s at the inner edge to 3.325 MiB/s at
the outer, and seeks of 35 ms plus 50 s/m under 1 mm or 75 ms plus 4.5 s/m beyond.
Rotational latency and the drive's read-ahead are left out.

Loads now take as long as on the console. A faster mode for play, which would have
to keep the order of the events that scripts time against loads, is left for later.

**Amended 2026-10-06: the drive reads ahead.** A second comparison with Dolphin put the
opening's cuts (frames 2300 to 3500 on `tools/routes/opening-second-battle.txt`) 9 to
10 frames late in the port. Tracing DVDReadAsyncPrio and its completion in both
(`fn_8023AB88` and `deliver_read` in the port) showed why: the game streams the
opening's 1.2 MiB file in 128 KiB reads, and Dolphin served each in 1.0 field on
average (0.7 for the sequential ones) against 2.4 in the port, so the file finished at
frame 1447 in Dolphin and 1454 in the port. Dolphin models the drive's read-ahead
(DVDInterface's ScheduleReads), and we take its model, which comes from hardware
tests, as the oracle:

- After each read the drive goes on reading the following blocks into a 1 MiB
  buffer. The buffer keeps the read's last two 32 KiB ECC blocks and the blocks after
  them, and fills at the streaming rate for that radius once the read is done.
- A block the buffer holds comes over at 32 MiB/s; a block it does not hold yet is
  streamed if the head is there. A read that starts before the buffer discards it.
  Any other read seeks, from wherever the read-ahead left the head.
- A seek also waits for the block to come round: the disc turns 28.5 times a second
  and a block's angle follows from its radius on a spiral with 0.74 um between turns.
  Each command costs 600 us besides.

Two fixes came with it. Aurora gives every file info a start of 0, so the drive took
every file for the disc's first bytes and never seeked between files;
`src/sdk/dvd.c` now reads each file's disc offset from the disc's fst.bin (through
nod). And under `--fast` a poll of the retrace count jumped to the next field boundary
even when a read ended sooner, so the loader, which polls the count while it streams a
file, took a buffered read a frame late; that poll now stops at the read's end, as a
poll on the host clock does (`src/host/vi.c`).

With both, measured the same way on the route under `--fast`: 1.00 field per 128 KiB
read (0.94 sequential), the opening file finishes at frame 1448, and the cuts between
2300 and 3500 line up with Dolphin's (best frame offsets 0, +1, 0 and -1 over four
300-frame windows, from +5 to +8 before). What is left unmodelled is the CPU's time:
`--fast` gives the game's own work no virtual time, so where Dolphin's frames stretch
to three fields while the loader decompresses, the port's stay at two. Dolphin also
samples the rotational latency at a time truncated to whole seconds; the port uses the
exact time, which changes single seeks but not their average (half a turn, 17.5 ms).
