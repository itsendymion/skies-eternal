#!/usr/bin/env python3
"""Run the port unattended, and never leave a process behind.

Scripted runs (--press routes, --capture, --cheat) used to be started by hand from
shell scripts, and a run whose script or agent died kept its window, CPU and memory
until someone killed it. This wrapper owns the run instead:

    tools/run/run.py [--build macos-asan] [--name NAME] [--timeout SECONDS] \\
                     [--log FILE] [--window] -- --disc <image> --fast --frames 28400 ...

- The port starts with --background (no Dock icon, no focus, no error dialog) unless
  --window is given.
- The run is recorded in the runs directory (PID file with the wrapper's PID). At
  startup the wrapper kills runs whose wrapper is gone, and an earlier run with the
  same --name.
- It waits while --max-running runs are live (default 3), so agents running in
  parallel do not pile up.
- The port is killed when the wrapper exits or is signalled, and when it runs past
  --timeout (a hang).
- The log goes to --log (default <runs dir>/<name>.log). Afterwards the wrapper prints
  a summary and exits non-zero when the port did, or when the log has a FATAL or an
  AddressSanitizer report.

    tools/run/run.py --list     live runs and their wrappers
    tools/run/run.py --reap     kill runs whose wrapper is gone
    tools/run/run.py --stop NAME
"""

from __future__ import annotations

import argparse
import os
import re
import signal
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
RUNS = Path(f"/tmp/skies-eternal-runs-{os.getuid()}")
FAILURE = re.compile(rb"\[FATAL: |ERROR: AddressSanitizer|SUMMARY: AddressSanitizer")


def alive(pid: int) -> bool:
    # A child that exited stays a zombie until it is waited for; that counts as gone.
    result = subprocess.run(["ps", "-o", "stat=", "-p", str(pid)], capture_output=True, text=True)
    state = result.stdout.strip()
    return bool(state) and not state.startswith("Z")


def command_of(pid: int) -> str:
    return subprocess.run(["ps", "-o", "command=", "-p", str(pid)], capture_output=True, text=True).stdout.strip()


def runs() -> list[tuple[str, int, int]]:
    """(name, port PID, wrapper PID) of each recorded run."""
    found = []
    for path in sorted(RUNS.glob("*.pid")):
        try:
            port, wrapper = (int(word) for word in path.read_text().split()[:2])
        except (OSError, ValueError):
            continue
        found.append((path.stem, port, wrapper))
    return found


def kill_run(name: str, port: int) -> bool:
    """Kill a recorded run's port process, if it is still the port."""
    (RUNS / f"{name}.pid").unlink(missing_ok=True)
    # The PID may have been reused since: only signal a skies-eternal process.
    if not alive(port) or "skies-eternal" not in command_of(port):
        return False
    os.kill(port, signal.SIGKILL)
    return True


def reap(quiet: bool = False) -> None:
    for name, port, wrapper in runs():
        if not alive(port):
            (RUNS / f"{name}.pid").unlink(missing_ok=True)
        elif not alive(wrapper) and kill_run(name, port) and not quiet:
            print(f"killed run {name} (PID {port}); its wrapper {wrapper} is gone", flush=True)


def live() -> list[tuple[str, int, int]]:
    return [run for run in runs() if alive(run[1])]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--build", default="macos-release", help="build preset directory under build/, or a binary path")
    parser.add_argument("--name", help="run name (default run-<wrapper PID>); a live run of the same name is killed")
    parser.add_argument("--log", type=Path, help="log file (default <runs dir>/<name>.log)")
    parser.add_argument("--timeout", type=float, default=3600, help="seconds before a hung run is killed")
    parser.add_argument("--max-running", type=int, default=3, help="wait while this many runs are live")
    parser.add_argument("--window", action="store_true", help="a normal window (no --background)")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--reap", action="store_true")
    parser.add_argument("--stop", metavar="NAME")
    parser.add_argument("port_args", nargs=argparse.REMAINDER, help="-- then the port's arguments")
    args = parser.parse_args()

    RUNS.mkdir(parents=True, exist_ok=True)
    if args.list:
        for name, port, wrapper in live():
            state = "wrapper live" if alive(wrapper) else "orphaned"
            print(f"{name}: PID {port}, wrapper {wrapper} ({state})")
        return 0
    if args.reap:
        reap()
        return 0
    if args.stop:
        for name, port, _ in runs():
            if name == args.stop:
                print("stopped" if kill_run(name, port) else "not running")
                return 0
        print("no such run")
        return 1

    port_args = args.port_args[1:] if args.port_args[:1] == ["--"] else args.port_args
    if not port_args:
        parser.error("give the port's arguments after --")
    binary = Path(args.build)
    if not binary.is_file():
        binary = REPO / "build" / args.build / "skies-eternal"
    name = args.name or f"run-{os.getpid()}"
    log = args.log or RUNS / f"{name}.log"

    reap()
    for other, port, _ in runs():
        if other == name and kill_run(other, port):
            print(f"killed the earlier run {name} (PID {port})", flush=True)
    waited = False
    while len(live()) >= args.max_running:
        if not waited:
            print(f"waiting: {len(live())} runs live (--max-running {args.max_running})", flush=True)
            waited = True
        time.sleep(5)
        reap()

    command = [str(binary), *port_args]
    if not args.window and "--background" not in command:
        command.append("--background")
    with open(log, "wb") as out:
        process = subprocess.Popen(command, stdout=out, stderr=subprocess.STDOUT, cwd=REPO)
    (RUNS / f"{name}.pid").write_text(f"{process.pid} {os.getpid()}\n")
    print(f"run {name}: PID {process.pid}, log {log}", flush=True)

    def finish(signum, _frame):
        kill_run(name, process.pid)
        sys.exit(128 + signum)

    for sig in (signal.SIGTERM, signal.SIGINT, signal.SIGHUP):
        signal.signal(sig, finish)
    timed_out = False
    try:
        status = process.wait(timeout=args.timeout)
    except subprocess.TimeoutExpired:
        timed_out = True
        process.kill()
        status = process.wait()
    finally:
        kill_run(name, process.pid)

    failures = [line.decode(errors="replace").strip() for line in open(log, "rb") if FAILURE.search(line)]
    tail = open(log, "rb").read()[-4096:].decode(errors="replace").strip().splitlines()[-1:]
    if timed_out:
        print(f"run {name}: killed after {args.timeout:.0f} s (hung?)")
    print(f"run {name}: exit {status}; {len(failures)} FATAL/AddressSanitizer line(s)")
    for line in failures[:5]:
        print(f"  {line}")
    if tail:
        print(f"  last line: {tail[0]}")
    return 1 if timed_out or status != 0 or failures else 0


if __name__ == "__main__":
    sys.exit(main())
