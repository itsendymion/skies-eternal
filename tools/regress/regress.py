#!/usr/bin/env python3
"""The replay suite: recorded sessions replayed on a build, compared between builds.

    regress.py list
        The sessions (tools/regress/sessions.json) and whether their files are here.
    regress.py record [--build PRESET|BINARY] [--label LABEL] [--only NAME,...]
                      [--jobs N] [--keep-captures] [--extra-args="ARGS"]
                      [--coverage] [--trace-fn NAMES] [--knock-out NAMES]
        Replays each session through tools/run/run.py under --fast --mute, each from
        its own copy of its memory card, and stores under build/regress/<label>/<name>/
        the --trace-rng file, the captures' pixel hashes, the card's files' hashes
        afterwards, the battles met and the log. The label defaults to the checkout's
        short commit (with -dirty when it has changes). --extra-args adds flags to
        every session (a looks-only option, for one). On a function trace build
        (-DSKIES_FUNCTION_TRACE=ON, docs/coverage.md), --coverage keeps each session's
        coverage.txt (what ran, when, how often, called by what), --trace-fn its
        trace-fn.txt, and --knock-out skips functions.
    regress.py compare [--exact | --state-only] LABEL_A LABEL_B
        Fails unless every session ran in both, every RNG trace is byte-identical,
        every capture pixel-identical (or, without --exact, within GPU rounding noise:
        no 16x16 cell's mean moved half a level) and every card file the same, naming
        the first frame that differs. --state-only compares the RNG traces and card
        files only and lists the captures that differ.

A restructuring commit that should change nothing (decision 0021) records the suite on
its build and on main's and compares the two. The development notes have the details.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
SESSIONS = REPO / "tools/regress/sessions.json"
OUT = REPO / "build/regress"
PLAY = Path(os.environ.get("SKIES_PLAY", Path.home() / "projects/skies-play"))
DISC = Path(os.environ.get("SKIES_DISC", Path.home() / "projects/skiesrebuilt-direct/Skies of Arcadia Legends (USA).rvz"))
FONT = Path(os.environ.get("SKIES_FONT", Path.home() / "projects/skies-eternal/font_western.bin"))

# Logged by the cheat engine, never written: they name what each session met.
WATCHES = """
0+ 32 0x803475CC ?    # regress: main mode (6 field, 7 battle)
0+ 32 0x80311AC4 ?    # regress: route (0x63 world map, 500 and up a ship battle)
"""
WATCH = re.compile(r"frame (\d+): watch 32-bit 0x(803475CC|80311AC4) = 0x([0-9A-Fa-f]+)")
CAPTURE = re.compile(r"frame_(\d+)\.png$")


def expand(text: str) -> Path:
    return Path(text.replace("{repo}", str(REPO)).replace("{play}", str(PLAY))).expanduser()


def load_sessions() -> list[dict]:
    return json.loads(SESSIONS.read_text())["sessions"]


def inputs(session: dict) -> list[Path]:
    """Every file the session needs, so a missing one skips it with a clear message."""
    paths = [DISC, FONT]
    for key in ("card", "press", "replay_pad", "autopilot"):
        if session.get(key):
            paths.append(expand(session[key]))
    paths += [expand(c) for c in session.get("cheat", [])]
    return paths


def missing(session: dict) -> list[Path]:
    return [p for p in inputs(session) if not p.exists()]


BLOCK = 16          # thumbnail cell, in capture pixels
NOISE = 0.5         # largest change of a cell's mean (0-255) that counts as GPU noise


def pixel_hash_and_thumbnail(png: Path):
    """The hash of the decoded pixels (PNG bytes can differ for the same pixels) and the
    mean of each 16x16 cell, which `compare` uses to tell GPU rounding noise (a pixel or
    two off by one level, 2026-11-14) from a real change."""
    import numpy
    from PIL import Image
    with Image.open(png) as image:
        image = image.convert("RGB")
        digest = hashlib.sha256(f"{image.width}x{image.height}".encode())
        digest.update(image.tobytes())
        pixels = numpy.asarray(image, dtype=numpy.float32)
    h, w = pixels.shape[0] // BLOCK * BLOCK, pixels.shape[1] // BLOCK * BLOCK
    cells = pixels[:h, :w].reshape(h // BLOCK, BLOCK, w // BLOCK, BLOCK, 3).mean(axis=(1, 3))
    return digest.hexdigest(), cells.astype(numpy.float32)


def card_hash(gci: Path) -> str:
    # A GCI file starts with its directory entry, whose +0x28 word is the time the file
    # was last written (the host clock); everything else is the save.
    data = bytearray(gci.read_bytes())
    data[0x28:0x2C] = bytes(4)
    return hashlib.sha256(data).hexdigest()


def label_of_checkout() -> str:
    head = subprocess.run(["git", "-C", str(REPO), "rev-parse", "--short", "HEAD"],
                          capture_output=True, text=True).stdout.strip() or "unknown"
    dirty = subprocess.run(["git", "-C", str(REPO), "status", "--porcelain", "--untracked-files=no"],
                           capture_output=True, text=True).stdout.strip()
    return head + ("-dirty" if dirty else "")


def events(log: Path) -> dict:
    battles, ship_battles = [], []
    mode = route = None
    for line in open(log, errors="replace"):
        m = WATCH.search(line)
        if not m:
            continue
        frame, value = int(m[1]), int(m[3], 16)
        if m[2] == "803475CC":
            if value == 7 and mode != 7:
                battles.append(frame)
            mode = value
        else:
            if 500 <= value < 1000 and not (route is not None and 500 <= route < 1000):
                ship_battles.append(frame)
            route = value
    return {"battles": battles, "ship_battles": ship_battles}


def trace_args(options, out: Path) -> list[str]:
    """The function trace build's flags for one session, writing into its folder."""
    args = []
    if options.coverage:
        args += ["--trace-coverage", str(out / "coverage.txt")]
    if options.trace_fn:
        args += ["--trace-fn", options.trace_fn, "--trace-fn-log", str(out / "trace-fn.txt")]
    if options.knock_out:
        args += ["--knock-out", options.knock_out]
    return args


def record_one(session: dict, binary: Path, root: Path, label: str, keep: bool, extra: list, options) -> dict:
    name = session["name"]
    out = root / name
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    lost = missing(session)
    if lost:
        result = {"name": name, "status": "skipped", "missing": [str(p) for p in lost]}
        print(f"skip {name}: missing {', '.join(map(str, lost))}", flush=True)
        (out / "result.json").write_text(json.dumps(result, indent=2) + "\n")
        return result

    card = out / "card"
    if session.get("card"):
        shutil.copytree(expand(session["card"]), card)
    else:
        card.mkdir()
    cheat = out / "cheat.txt"
    cheat.write_text("".join(expand(c).read_text() + "\n" for c in session.get("cheat", [])) + WATCHES)
    captures = out / "captures"
    captures.mkdir()

    args = ["--disc", str(DISC), "--font", str(FONT), "--fast", "--mute",
            "--card-dir", str(card), "--cheat", str(cheat),
            "--trace-rng", str(out / "rng.txt"),
            "--capture", ",".join(map(str, session["captures"])), "--capture-dir", str(captures),
            "--frames", str(session["frames"])]
    if session.get("press"):
        args += ["--press", expand(session["press"]).read_text().strip()]
    if session.get("replay_pad"):
        args += ["--replay-pad", str(expand(session["replay_pad"]))]
    if session.get("autopilot"):
        args += ["--autopilot", str(expand(session["autopilot"]))]
    if session.get("autopilot_text"):
        script = out / "autopilot.ap"
        script.write_text(session["autopilot_text"])
        args += ["--autopilot", str(script)]
    args += session.get("args", [])
    args += trace_args(options, out)
    args += extra

    log = out / "run.log"
    timeout = 600 + session["frames"] // 20
    if options.coverage or options.trace_fn or options.knock_out:
        timeout *= 3  # every game call goes through a wrapper; logging is slower still
    command = [sys.executable, str(REPO / "tools/run/run.py"), "--build", str(binary),
               "--name", f"regress_{label}_{name}", "--log", str(log),
               "--timeout", str(timeout), "--"] + args
    print(f"start {name}: {session['frames']} frames", flush=True)
    began = time.monotonic()
    with open(out / "run.out", "w") as wrapper_out:
        code = subprocess.call(command, stdout=wrapper_out, stderr=subprocess.STDOUT)
    seconds = round(time.monotonic() - began, 1)

    text = log.read_text(errors="replace") if log.exists() else ""
    ran = re.search(r"ran (\d+) frames; stopping", text)
    import numpy
    hashes, thumbnails = {}, {}
    for png in sorted(captures.glob("*.png"), key=lambda p: int(CAPTURE.search(p.name)[1])):
        frame = CAPTURE.search(png.name)[1]
        hashes[frame], thumbnails[frame] = pixel_hash_and_thumbnail(png)
    numpy.savez_compressed(out / "thumbnails.npz", **thumbnails)
    if not keep:
        shutil.rmtree(captures)
    cards = {}
    for gci in sorted(card.rglob("*.gci")):
        if "_deleted" not in gci.parts:
            cards[str(gci.relative_to(card))] = card_hash(gci)

    problems = []
    if code != 0:
        problems.append(f"run.py exited {code} (see run.out)")
    if not ran or int(ran[1]) != session["frames"]:
        problems.append(f"ran {ran[1] if ran else 'no'} frames of {session['frames']}")
    absent = [f for f in map(str, session["captures"]) if f not in hashes]
    if absent:
        problems.append(f"no capture at {', '.join(absent)}")
    result = {"name": name, "status": "failed" if problems else "ok", "problems": problems,
              "frames": session["frames"], "seconds": seconds, "captures": hashes,
              "cards": cards, **events(log)}
    (out / "result.json").write_text(json.dumps(result, indent=2) + "\n")
    print(f"done {name}: {result['status']} in {seconds:.0f} s"
          + (f" ({'; '.join(problems)})" if problems else ""), flush=True)
    return result


def cmd_record(args) -> int:
    binary = Path(args.build)
    if not binary.is_file():
        binary = REPO / "build" / args.build / "skies-eternal"
    if not binary.is_file():
        sys.exit(f"regress.py: no build at {binary}")
    try:
        import numpy  # noqa: F401
        import PIL  # noqa: F401
    except ImportError:
        sys.exit("regress.py: needs Pillow and NumPy for the captures (pip install pillow numpy)")
    label = args.label or label_of_checkout()
    if not re.fullmatch(r"[\w.-]+", label):
        sys.exit(f"regress.py: label {label!r} must be letters, digits, '.', '-' or '_'")
    sessions = load_sessions()
    if args.only:
        wanted = args.only.split(",")
        unknown = set(wanted) - {s["name"] for s in sessions}
        if unknown:
            sys.exit(f"regress.py: no session {', '.join(sorted(unknown))}")
        sessions = [s for s in sessions if s["name"] in wanted]
    root = OUT / label
    root.mkdir(parents=True, exist_ok=True)
    extra = shlex.split(args.extra_args or "")
    print(f"recording {len(sessions)} session(s) on {binary} as {root}", flush=True)
    began = time.monotonic()
    # Longest first, so the slowest session starts at once. run.py's own cap on live
    # runs (3, shared with every other session on this Mac) still applies.
    sessions.sort(key=lambda s: -s["frames"])
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        results = list(pool.map(lambda s: record_one(s, binary, root, label, args.keep_captures, extra, args),
                                sessions))
    head = subprocess.run(["git", "-C", str(REPO), "rev-parse", "HEAD"], capture_output=True, text=True).stdout.strip()
    summary = {"label": label, "build": str(binary), "commit": head,
               "recorded": time.strftime("%Y-%m-%d %H:%M:%S"),
               "seconds": round(time.monotonic() - began, 1),
               "extra_args": extra,
               "trace": {"coverage": args.coverage, "trace_fn": args.trace_fn, "knock_out": args.knock_out},
               "sessions": {r["name"]: r["status"] for r in results}}
    (root / "record.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(f"recorded {label} in {summary['seconds']:.0f} s: "
          + ", ".join(f"{n} {s}" for n, s in summary["sessions"].items()))
    return 0 if all(r["status"] != "failed" for r in results) else 1


def first_trace_difference(a: Path, b: Path) -> str:
    with open(a, "rb") as fa, open(b, "rb") as fb:
        for line_a, line_b in zip(fa, fb):
            if line_a != line_b:
                return f"frame {line_a.split()[0].decode()}: {line_a.strip().decode()} vs {line_b.strip().decode()}"
    return "one trace is a prefix of the other (lengths differ)"


def resolve(label: str) -> Path:
    path = Path(label)
    return path if path.is_dir() else OUT / label


def cmd_compare(args) -> int:
    a, b = resolve(args.label_a), resolve(args.label_b)
    for root in (a, b):
        if not root.is_dir():
            sys.exit(f"regress.py: no record at {root}")
    names = sorted({p.parent.name for p in a.glob("*/result.json")} | {p.parent.name for p in b.glob("*/result.json")})
    failures = 0
    for name in names:
        ra, rb = (json.loads((r / name / "result.json").read_text()) if (r / name / "result.json").exists() else None
                  for r in (a, b))
        if ra is None or rb is None:
            print(f"{name}: FAIL, recorded only in {a.name if ra else b.name}")
            failures += 1
            continue
        if ra["status"] == "skipped" and rb["status"] == "skipped":
            print(f"{name}: skipped in both")
            continue
        if ra["status"] != "ok" or rb["status"] != "ok":
            print(f"{name}: FAIL, {a.name} {ra['status']}, {b.name} {rb['status']}"
                  + "".join(f"; {p}" for p in ra.get("problems", []) + rb.get("problems", [])))
            failures += 1
            continue
        notes = []
        ta, tb = a / name / "rng.txt", b / name / "rng.txt"
        if ta.read_bytes() != tb.read_bytes():
            notes.append(f"RNG trace differs from {first_trace_difference(ta, tb)}")
        frames = sorted(set(ra["captures"]) | set(rb["captures"]), key=int)
        differing = [f for f in frames if ra["captures"].get(f) != rb["captures"].get(f)]
        noisy = []
        if differing:
            import numpy
            with numpy.load(a / name / "thumbnails.npz") as na, numpy.load(b / name / "thumbnails.npz") as nb:
                for f in differing:
                    if f in na and f in nb and na[f].shape == nb[f].shape:
                        change = float(numpy.abs(na[f] - nb[f]).max())
                        if args.state_only:
                            noisy.append(f"{f} ({change:.1f})")
                            continue
                        if change < NOISE and not args.exact:
                            noisy.append(f"{f} ({change:.3f})")
                            continue
                        notes.append(f"capture at frame {f} differs (a 16x16 cell's mean moved {change:.1f} levels)")
                    else:
                        notes.append(f"capture at frame {f} is missing or another size in one record")
        cards = sorted(set(ra["cards"]) | set(rb["cards"]))
        changed = [c for c in cards if ra["cards"].get(c) != rb["cards"].get(c)]
        if changed:
            notes.append(f"card files differ: {', '.join(changed)}")
        if notes:
            print(f"{name}: FAIL, " + "; ".join(notes)
                  + (f"; captures differ at frame {', '.join(noisy)}" if noisy and args.state_only else ""))
            failures += 1
        else:
            print(f"{name}: same ({ra['frames']} frames, {len(frames)} captures, {len(cards)} card files, "
                  f"battles at {', '.join(map(str, ra['battles'])) or 'none'}"
                  + (f"; ship battles at {', '.join(map(str, ra['ship_battles']))}" if ra.get("ship_battles") else "")
                  + ")" + (f"; {'captures differ' if args.state_only else 'within GPU noise'} at frame "
                           f"{', '.join(noisy)}" if noisy else ""))
    print("PASS" if not failures else f"FAIL: {failures} session(s) differ")
    return 1 if failures else 0


def cmd_list(_args) -> int:
    for session in load_sessions():
        lost = missing(session)
        state = "ready" if not lost else "missing " + ", ".join(map(str, lost))
        print(f"{session['name']:10} {session['frames']:>7} frames  {state}\n           {session['about']}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("list").set_defaults(run=cmd_list)
    record = sub.add_parser("record")
    record.add_argument("--build", default="macos-release", help="build preset directory under build/, or a binary")
    record.add_argument("--label", help="record name under build/regress (default: the checkout's short commit)")
    record.add_argument("--only", help="comma-separated session names")
    record.add_argument("--jobs", type=int, default=2, help="sessions run at once (run.py caps live runs at 3)")
    record.add_argument("--keep-captures", action="store_true", help="keep the PNGs (they are large)")
    record.add_argument("--extra-args", help="arguments added to every session's (one string, split as a shell does), "
                                             "such as --extra-args=--day-night=4 (with the =, since the value starts with --)")
    record.add_argument("--coverage", action="store_true",
                        help="keep each session's coverage.txt (function trace build; tools/coverage/report.py)")
    record.add_argument("--trace-fn", help="log these functions' calls to each session's trace-fn.txt "
                                           "(function trace build; --trace-fn-frames and the rest via --extra-args)")
    record.add_argument("--knock-out", help="skip these functions (function trace build; NAME[=VALUE],...)")
    record.set_defaults(run=cmd_record)
    compare = sub.add_parser("compare")
    compare.add_argument("label_a")
    compare.add_argument("label_b")
    compare.add_argument("--exact", action="store_true", help="fail on any pixel difference, GPU noise included")
    compare.add_argument("--state-only", action="store_true",
                         help="compare the game's state only (RNG traces, card files), listing captures that differ: "
                              "for a looks-only option such as --day-night")
    compare.set_defaults(run=cmd_compare)
    args = parser.parse_args()
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
