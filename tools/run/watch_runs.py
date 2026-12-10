#!/usr/bin/env python3
"""Watch long unattended runs (oracle.py replays, soak runs) without a Claude session.

Started detached (`--detach`), it outlives the session that launched it: Claude Code's
own background watchers end when its process restarts, and a stuck Dolphin replay then
sat unnoticed for a night. For each LOG it reports, once:

  finished  a line matches --done (default: `replay exit`, `followed to`, `replayed`)
  failed    a line matches --fail (default: OSFatal, Traceback, FATAL, AddressSanitizer)
  stalled   the log has not grown for --stall seconds (and, with --kill PATTERN,
            the processes matching PATTERN are stopped so the run ends)

Each report goes to a macOS notification on this Mac and a line in --status (default
build/watch_runs.status), which a later session reads to catch up. It exits when every
log has been reported.

    tools/run/watch_runs.py --detach --name tenkou build/soak/dolphin40188.out
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import time
from pathlib import Path

DONE = r"replay exit|followed to port frame|: replayed \d+ changes|^run \S+: exit"
FAIL = r"OSFatal|Traceback|\[FATAL|ERROR: AddressSanitizer|did not answer"


def notify(title: str, text: str) -> None:
    # The text goes in as arguments, so quotes in a log line cannot break the script.
    script = "on run argv\ndisplay notification (item 2 of argv) with title (item 1 of argv)\nend run"
    subprocess.run(["osascript", "-e", script, title, text], check=False, capture_output=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--name", default="runs", help="shown in the notification title")
    parser.add_argument("--stall", type=int, default=600, help="seconds without log growth")
    parser.add_argument("--done", default=DONE)
    parser.add_argument("--fail", default=FAIL)
    parser.add_argument("--kill", help="pkill -f pattern for a stalled run's processes")
    parser.add_argument("--status", type=Path, default=Path("build/watch_runs.status"))
    parser.add_argument("--every", type=int, default=30, help="seconds between looks")
    parser.add_argument("--detach", action="store_true", help="fork into its own session and return")
    args = parser.parse_args()

    if args.detach:
        argv = [a for a in sys.argv if a != "--detach"]
        log = args.status.with_suffix(".log")
        log.parent.mkdir(parents=True, exist_ok=True)
        with open(log, "a") as out:
            process = subprocess.Popen([sys.executable] + argv, stdout=out, stderr=out,
                                       stdin=subprocess.DEVNULL, start_new_session=True)
        print(f"watching {len(args.logs)} log(s) as pid {process.pid}; reports in {args.status}")
        return 0

    done, fail = re.compile(args.done, re.M), re.compile(args.fail, re.M)
    pending = {log: time.time() for log in args.logs}
    sizes = {log: -1 for log in args.logs}

    def report(log: Path, state: str, detail: str) -> None:
        line = f"{time.strftime('%Y-%m-%d %H:%M:%S')} {args.name} {log} {state}: {detail}"
        args.status.parent.mkdir(parents=True, exist_ok=True)
        with open(args.status, "a") as out:
            out.write(line + "\n")
        print(line, flush=True)
        notify(f"Skies {args.name}: {state}", f"{log.name}: {detail}"[:180])
        del pending[log]

    while pending:
        for log in list(pending):
            text = log.read_text(errors="replace") if log.exists() else ""
            if fail.search(text):
                report(log, "failed", fail.search(text).group(0) + " — " +
                       text[fail.search(text).start():].splitlines()[0][:120])
            elif done.search(text):
                report(log, "finished", text.strip().splitlines()[-1][:120])
            elif len(text) != sizes[log]:
                sizes[log], pending[log] = len(text), time.time()
            elif time.time() - pending[log] > args.stall:
                if args.kill:
                    subprocess.run(["pkill", "-f", args.kill], check=False)
                last = text.strip().splitlines()[-1][:120] if text.strip() else "(empty)"
                report(log, "stalled", f"quiet {args.stall}s, last: {last}"
                       + (f"; stopped {args.kill}" if args.kill else ""))
        time.sleep(args.every)
    return 0


if __name__ == "__main__":
    sys.exit(main())
