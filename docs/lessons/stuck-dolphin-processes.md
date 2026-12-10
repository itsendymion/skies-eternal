# Stuck Dolphins and orphaned port runs: start and stop processes through the tools

**Rule:** start and stop the oracle Dolphin with `tools/oracle/oracle.py launch` and
`stop`, and run the port unattended through `tools/run/run.py`. Kill only the PID you
started. Processes started from ad-hoc scripts outlive the scripts and agents that
started them, and a host full of them breaks the automation that is still running.

## Symptom

- Dolphins that were "killed" kept running, each holding memory and a window. A dozen
  of them pushed the host's load average past 100.
- Port runs outlived their scripts too: five port windows sat in the Dock, one of them
  an ASan run suspended for 11 hours.
- With the load average near 100, `advance_frames` of a few hundred frames failed with
  "timed out waiting for pause", and the Dolphin then sat at 0% CPU or exited. A
  frame-dumping Dolphin stopped writing dumps without an error.

## Cause

**The stop confirmation.** The oracle runs Dolphin with a private `-u` user dir, which
starts from defaults. So the stop confirmation the owner had turned off in their own
Dolphin was back on. A plain `kill` then left the process waiting on "Do you want to
stop the current emulation?", and it survived the kill.

**Port runs.** A port started by a script has a Dock icon, takes focus, and on a
startup error shows a dialog that keeps the process waiting. Nothing killed it when the
script or agent that started it went away.

## Other ways processes went wrong

- **One Dolphin per socket.** A second instance started on the same socket path leaves
  both running, and breakpoints then seem not to fire.
- **A killed automation client** (`pkill` on the driver script in the middle of a call)
  left the socket refusing every new client; only `oracle.py launch` again got it back.
- **`pkill -f` on a pattern the command line doesn't contain** (a relative `drive.py`)
  kills nothing, and the driver's own restart logic then launches more Dolphins on the
  same socket.
- **A pattern another run can match.** A run.py capture to frame 40000 ended after 1.5
  minutes with exit 0, no FATAL and no captures (the log stopped at a musyx bank load,
  then "Device lost"). An lldb seed-trace helper had ended with
  `pkill -f "skies-eternal --disc.*--frames 40000 "`, which also matched the capture
  run's command line; aurora's SIGTERM teardown looks like a normal end. Found by the
  timing: the lldb run had finished in the same minute. Let lldb end its own process
  (`-k kill`) or kill the PID you started.
- **`pgrep -f name.py` in a wait loop** matches the waiting shell itself.
- Dolphin rewrites the user dir's `Config/*.ini` on exit, so stop it before editing
  Logger.ini.

## Fix

**`oracle.py launch`** starts Dolphin with automation on and
`-C Main.Interface.ConfirmStop=False`, and also sets ConfirmStop in the user dir's
Dolphin.ini, for runs not started by `launch`. It records the PID in the user dir, and
first stops the instance an earlier run left there. **`oracle.py stop`** sends SIGTERM,
then SIGKILL after five seconds. **`launch --foreground`** stays attached and stops
Dolphin when the launcher exits or is signalled, so an agent that dies does not leave
one behind. Only the Dolphin recorded in that user dir is ever touched, never another
session's or the owner's. Tested: launch, a memory read, stop, a stale-instance kill on
relaunch, and a foreground SIGTERM.

**The port's `--background`** (opt-in, separate from `--fast`): on macOS the game gets
no Dock icon (activation policy accessory) and does not take focus
(`SDL_HINT_MAC_BACKGROUND_APP`), and startup errors are logged without a dialog. The
window still shows: a hidden window is not an option, because aurora pauses one.

**`tools/run/run.py`** starts the port with `--background` (`--window` opts out) and
records the run. It kills the port when the wrapper exits, is signalled, or passes
`--timeout` (a hang). At startup it kills runs whose wrapper is gone and an earlier run
with the same `--name`. It waits while `--max-running` runs are live (default 3). It
prints a summary and exits non-zero when the port fails or the log has a FATAL or an
AddressSanitizer report. It also has `--list`, `--reap` and `--stop NAME`. Tested on
the Mac (release build): a background run reports `type="UIElement"` in `lsappinfo` (no
Dock icon), captures a normal frame and exits 0 at `--frames`; `--timeout 10` killed a
long run; after the wrapper was killed with `kill -9`, `--reap` killed the orphaned
port; SIGTERM to the wrapper killed the port.

**Under load**, keep each automation call short: advance at most 10 frames per call,
save a state every few hundred frames and resume from it, and check the newest frame
dump's time.
