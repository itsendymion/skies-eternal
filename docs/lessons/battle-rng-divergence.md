# The random battle on Alfonso's ship diverges: fn_8002EB4C's halfword order

**Rule:** when a battle differs from Dolphin with every seed matched, log every RNG
call in both, prove the logs have no gaps, diff the two streams, and follow the first
call that differs back to the decision that caused it. Dolphin's JIT drops log-only
breakpoint hits unless branch following is off.

## Symptom

With every seed matched, the random battle on Alfonso's ship (it starts at port frame
21386, Dolphin 21383) took other turns in the port, and the port's battle ran 270
frames longer. The two opening battles looked different too: a "different camera" at
10630.

## Cause

fn_8002EB4C picks a battle actor's reaction mode. The two candidate modes are the
halfwords of lbl_80348548, 0x000D then 0x000C. The decomp copies the word into a u32
and reads it through an s16 pointer. On the big-endian console that yields the high
halfword first, 0x0D; on the little-endian host it yielded the low halfword first,
0x0C. So a random pick of 0 chose reaction 0x0C (a plain attack) where retail chose
0x0D (the counter attack).

The random roll itself was the same on both sides. Only the table order differed. But
the reaction decides a camera request: an actor's state with flag 8 at +0xEC is picked
up by fn_80015580, which sets flag 0x10000000 of the camera globals (+0x48) and spawns
fn_80015640, and camera mode 11 (+0x19A, written by fn_80014474) follows. In Dolphin
enemy 3 had taken reaction 0x0D 40 frames earlier, and mode 11 ran; in the port it took
0x0C, mode 11 had not run, and the overview camera (fn_80014474) drew a new height with
fn_800608C8, the six-step random camera value that fn_800125A8 also uses for its orbit
yaw. That extra call moved every later roll onto another consumer.

## How it was found

1. **Match every seed.** The battle RNG is seeded from `OSGetTick` in fn_8000A118
   state 1. fn_80101264 also reseeds `lbl_803469A8` from `OSGetTick` at every scene
   load (frames 367 and 1419 of the opening, then 10948, 11267, 12797 and 18854 on the
   route). The port's seeds are written into Dolphin. Even then call counts drift,
   because the same per-frame pattern of calls starts a few frames later in the port:
   count the calls since the seed in both (step the LCG) before blaming the seed.
2. **Log every call in Dolphin with log-only breakpoints.** A `log_on_hit` breakpoint
   on rand's `blr` (0x8025ECE0: r3 the result, r4 the LCG state before the call, LR
   the caller), plus one on the frame function fn_801DC420 to mark frames, gives the
   whole stream in Dolphin's log at full speed. The log needs `MI = True` under
   `[Logs]` and `WriteToFile = True` in the `-u` dir's Logger.ini, and an existing
   `Logs/` directory.
3. **Wrong turn: the log had gaps.** With branch following on, Dolphin's JIT compiles
   small callees into their callers' blocks, and the breakpoint silently missed them:
   338 of 875 calls over battle 1 were missing, and there were gaps even with the
   breakpoint set before `load_state`. Fix: start Dolphin with
   `-C Main.Core.JITFollowBranch=False`.
4. **The chain check.** Each logged r4 must step to the next logged r4 by one LCG step,
   `x * 0x41C64E6D + 0x3039`. With branch following off, every logged state stepped to
   the next: zero gaps.
5. **Log the port.** An lldb breakpoint on fn_8025ECC4's `ret` (w0 the result, lr the
   caller), enabled only inside the frames of interest, keeps the run fast.
6. **Diff the opening battles first.** They drew identical streams: 877 and 874 calls,
   the same callers and values, frames within 2, but for one call 11 frames late in
   Dolphin (still open). The "different camera" at 10630 was the same cut a frame
   apart. So the method worked, and the opening battles were not the problem.
7. **Wrong turn: the presses.** Route presses fall at absolute frames, and the random
   encounter on Alfonso's ship started 3 frames apart (21386 in the port, 21383 in
   Dolphin). So each A press reached the battle 3 frames earlier in the port. A cuts
   the intro countdown short (fn_800304DC state 17), so the port's battle ran 3 frames
   ahead. Subtracting the offset from Dolphin's presses after the encounter made the
   streams match frame for frame.
8. **The first difference.** On Alfonso's ship the streams agreed until call #163,
   322 frames after the seed, where the port made one extra call: the overview
   camera's random height (fn_800608C8 from fn_80014474). Dolphin skipped it because
   camera mode 11 ran first. Following mode 11 back (fn_80015580 picks up flag 8 at
   +0xEC) led to enemy 3's reaction 40 frames earlier: 0x0D in Dolphin, 0x0C in the
   port, from the same roll. fn_8002EB4C read the two modes as the halves of a copied
   u32.

## Evidence

- Before the fix: identical streams up to call #163, then one extra port call, and
  every later roll on another consumer; the port's battle ran 270 frames longer.
- After the fix: all 1,138 RNG calls of that battle match Dolphin in caller and value,
  and the battle ends on the matching frame. The two opening battles' streams are
  unchanged.
- Later, the Antonio boss intro and first turns, with no cheat on either side, made
  the same four random-number calls between frames 28429 and 28780, with the same
  generator states and callers, the same turn order and counter attack.
- Side effect: the fix shortened the random battle, which changed a later seed
  (ac4e63b9 became 961d96dc), so the Dolphin save states made before it were stale.

## Fix

The override of fn_8002EB4C declares the table as the two halfwords it is, so the
loader swaps each one and they are read in retail order. The same class (a value
stored at one width and read at a narrower one) was then swept across the units:
[byte-order-sweep.md](byte-order-sweep.md).
