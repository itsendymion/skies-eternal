# Breakpoint stops Dolphin let go by unseen

**Rule:** a debugger stop is only as reliable as the moment it is announced. Before
pairing the port's calls with Dolphin's breakpoint stops, count the stops against
Dolphin's own hit counter (`oracle.py breakcheck`); a harness that looks at the pause
state can't tell a stop it handled from one Dolphin never reported.

## Symptom

In the final soak (sessions 43-44, 2026-11-21) `oracle.py replay --rng-break` writes the
port's random state into Dolphin at each listed call of a drawing function. Some calls
never reached the harness as breakpoint stops: the last battle's boss attack at port
frame 8,115 (in the frame of member 0's Attack), and on Zelos's turn 5 the enemy's slot 2
and 3 plays. A different set went missing each run, and the second call in a frame went
missing most. Every later state then went to the call after its own. Two harness faults
were fixed first (states sorted by value, and a `resume` straight after a stop read as
still paused; `resume_stop`), but stops still went missing, so the replay paired calls by
state as a workaround (817cd68) and the cause was left as a follow-up.

## Cause

Four races in the Dolphin AI build (`~/projects/dolphin-ai`), all between
the CPU thread stopping at a breakpoint and the automation server announcing it. The
first one lost nearly all the stops.

1. **A stop inside a status read was never announced.** `get_status` and `read_memory`,
   called while the game runs, take a `CPUThreadGuard`, which is `CPUManager::PauseAndLock`:
   it sets `m_state_paused_and_locked`, asks for `Stepping`, and waits for the CPU thread
   to leave its run loop. The JIT finishes its slice first. A breakpoint hit in that slice
   calls `Break()`, which, seeing the lock, only sets `m_state_system_request_stepping`.
   The run loop then exits, and `Run()` calls `NotifyPausedFromCPUThread` only
   `if (m_state == Stepping && !m_state_paused_and_locked)`, so it skips it. When the
   lock is released the CPU stays stopped at the breakpoint (the system asked for
   stepping), but no pause event was published: `m_pause_generation` stays put and
   `last_pause` still describes the previous stop. The same happens when the breakpoint
   fired just before the lock and the CPU thread reached the check after it. The harness
   read "paused" with the old stop's frame, pc and hit count, took it for the stop it had
   just handled, resumed, and Dolphin stepped over the breakpoint. The harness polls
   status straight after each resume (`resume_stop`), which is exactly when a second call
   in the same frame is hit. That is why second calls went missing most.
2. **"Paused" before the stop was announced.** `Break()` sets `Stepping` at once, so
   `get_status` reads "paused" while the CPU thread is still leaving the run loop and
   hasn't published the event. A `resume` in that gap sets `Running` again. The JIT reads
   the state just after its breakpoint call, finds `Running`, and carries on. The stop is
   gone and its pending event lingers to mislabel the next pause.
3. **An explicit pause relabelled a breakpoint's.** `Core::SetState(Paused)` (the
   `pause` the harness sends in `pause_and_wait`) always sets the pending pause event to
   ExplicitPause, replacing a breakpoint's event that hadn't been published yet. The
   harness then saw an explicit pause at the breakpoint's address, which it doesn't
   handle as a breakpoint, and resumed past it.
4. **JIT blocks compiled in a pause window had no breakpoint checks.** JitArm64 and Jit64
   leave out the breakpoint check, and compile one-instruction unlinked blocks, when
   `IsStepping()` is true at compile time. That is meant for the debugger's single step,
   but `IsStepping()` is also true while the run loop finishes its slice after a pause
   request or a `PauseAndLock`. A block compiled then stays cached without its check, so
   the breakpoint would stay dead until the block was invalidated. This was found by
   reading the code; it isn't separated from the others in the measurements below.

## How it was found

The thread read the automation server (`Source/Core/Core/Automation/AutomationServer.cpp`),
`CPUManager` (`HW/CPU.cpp`) and the breakpoint path (`PowerPC.cpp`, `JitArm64/Jit.cpp`)
for the path from a breakpoint hit to the `paused` event, looking for any step that
could stop the CPU without publishing. `CPUThreadGuard` in `HandleGetStatus` led to
race 1.

To measure it, `oracle.py breakcheck <address>` handles stops the way `replay
--rng-break` does: it reads registers and memory at each stop, resumes, and polls status
until Dolphin has left the stop, with `--reads` adding memory reads while the game runs,
as `--sync` does. It then compares each seen stop's `last_pause.match.num_hits`, Dolphin's
own count of hits on that breakpoint, with the last one. A step of more than one is a
stop the harness never saw.

## Evidence

`breakcheck 8025ECC4` (rand) in the Zelos battle, from the soak's checkpoint at port
frame 30,700, on the Mac. "Old" is the build the soaks ran, `oracle-app/DolphinQt.app`
(Oct 8). Since that build the only source changes are the patched files.

| build | mode | stops seen | Dolphin's hits | unseen | time |
|---|---|---|---|---|---|
| old | plain | 53 | 3,254 | 3,200 | 240 s |
| old | `--reads` | 45 | 3,153 | 3,107 | 240 s |
| fixed | plain | 3,000 | 3,001 | 0 | 4 s |
| fixed | `--reads` | 3,000 | 3,001 | 0 | 5 s |
| fixed | `--generations` | 3,000 | 3,001 | 0 | 4 s |
| fixed | `--reads --generations` | 30,000 | 30,001 | 0 | 154 s |

(The last hit in each fixed run is the stop pending when the run ended.) `breakcheck`
reports Dolphin's total from `list_breakpoints` as well as the gaps between seen stops. An
early version counted only the gaps, and that misses every hit after the last seen stop:
an old-build `--reads` run said "0 not seen" when 183 of its 184 hits had gone unseen.

Under this tight polling the old build announced only about one stop in sixty (the
replay's own loop waits on `wait_frames` between polls, so it lost far fewer). The fixed
build also handles stops much faster: 3,000 in 4 seconds, against about 50 in 240 seconds
before, because no poll now waits on a stop that was never announced.

The real case: the final soak's replay of the last battle (`replay --rng-break`, run
"final6"), resumed from its checkpoint at port frame 20,000 and run to 25,000 on both
builds side by side. The old build missed the states of port frames 21,527, 22,020 and
22,421, the same three final6's own log missed, so the loss reproduces exactly; it made
18 breaks. The fixed build missed none and made 22. (Resuming a checkpoint also logs
"passed ... (a call not seen)" for states from before frame 20,000 on both builds: the
checkpoint's `.json` doesn't record which `--rng-break` states were already used. Only
states from frame 20,000 on were counted.)

Dolphin's unit tests (1,047, including the 24 automation tests) pass on the fixed build.

## Fix

`tools/oracle/dolphin-ai/unseen-stops.patch` (applied to the dolphin-ai tree, which
has no remote):

- `CPUManager` remembers a stop the run loop made under a `PauseAndLock`
  (`m_state_stop_unreported`). Once the lock is released, if the CPU is still stopped,
  the CPU thread announces it (race 1).
- `CPUManager::WaitForStopReported` waits until the CPU thread has left the run loop and
  announced its stop. The server's `get_status`, `pause`, `resume` and
  `wait_for_pause_or_break` call it first (`SettlePause`), so "paused" always comes with
  the stop it belongs to (race 2).
- `get_status` returns `pause_generation`, the count of announced stops. `resume` takes
  an optional `pause_generation` and refuses (`resumed: false`, with the newer stop) if
  a stop came after that one, so a client can never resume past a stop it hasn't seen.
- An explicit pause no longer replaces a pending breakpoint, memcheck or frame-step
  event (race 3).
- The JIT's single-step decisions use `CPUManager::IsSingleStepping()`, which is true
  only outside the run loop (race 4).
- **A hang the stress test found.** The first long `breakcheck` run deadlocked the
  patched build: the automation thread sat in `PauseAndLock` while the CPU kept running
  JIT code. Upstream Dolphin has the same race in `CPUManager::Run`. To step off a
  breakpoint, it sets `Stepping`, single-steps in the interpreter, and writes `Running`
  back outside the state lock. A `PauseAndLock` that arrives during that step has its
  `Stepping` overwritten, so the CPU runs on and the lock waits for an idle CPU that never
  comes. Before the fix the race was rarer, because a lost stop made each poll slow. Now
  the step sets and clears `Stepping` under the state lock. It writes `m_state` directly,
  because `SetStateLocked` would clear the temporary breakpoints a step over or step out
  has just set. A counter, `m_state_change_count`, goes up on every `SetStateLocked`, and
  the step restores `Running` only if the counter hasn't moved and the state is still
  `Stepping`. Otherwise the CPU thread skips the run loop and goes straight to the stop
  and report path. (The hung process's sample is in `~/projects/dolphin-old-unseen/run/`
  on the Mac.)

The fixed build is installed where the soaks run it, `~/projects/dolphin-ai/oracle-app/DolphinQt.app`
(`breakcheck 8025ECC4 --stops 3000 --reads --generations` on the installed copy: 3,000 of
3,001 hits seen, 0 unseen). The old build is kept at `~/projects/dolphin-old-unseen/DolphinQt.app`.
To rebuild, use `build-unseen`, not `build-app`: `build-app`'s cache still points at the
removed `/Applications/Xcode.app` and fails on libc++ headers. `build-unseen` was configured in
`~/projects/dolphin-ai` with

    DEVELOPER_DIR=/Applications/Xcode-beta.app/Contents/Developer cmake -S . -B build-unseen -G Ninja \
      -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/opt/homebrew -DQt6_DIR=/opt/homebrew/lib/cmake/Qt6 \
      -DENABLE_ANALYTICS=OFF -DENABLE_AUTOUPDATE=OFF -DENABLE_CUBEB=OFF -DENABLE_SDL=OFF \
      -DENABLE_VULKAN=OFF -DUSE_MGBA=OFF -DUSE_RETRO_ACHIEVEMENTS=OFF -DENABLE_TESTS=ON

Then `cd build-unseen && DEVELOPER_DIR=… ninja dolphin-emu` builds
`Binaries/DolphinQt.app`; copy that into `oracle-app` with `ditto`. Build the unit tests with `ninja tests`
and run `./Binaries/Tests/tests`. After any rebuild, run `breakcheck`.

`oracle.py replay` keys stops by `pause_generation` when the build has it, and resumes
with it (`resume_seen`). The pairing by state from 817cd68 stays as a safety net and logs
"a call not seen" if it ever triggers.
