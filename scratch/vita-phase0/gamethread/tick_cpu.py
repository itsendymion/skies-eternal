#!/usr/bin/env python3
"""Main-thread CPU per game tick of the port under --fast (flat out), by scene.

    tick_cpu.py --build BINARY --out DIR [--frames 35000]

Replays the replay suite's "opening" session (tools/regress/sessions.json: boot, title,
New Game, the opening's battles, Pirate Isle, the world map) under --fast --mute, and
polls the main thread's CPU time (ps -M) against the field count the RNG trace has
flushed (every 256 fields). Writes DIR/samples.txt: "field main_cpu_s wall_s instructions cycles process_cpu_s"
(instructions and cycles of the whole process, from rus.c).
"""
import argparse, json, os, re, subprocess, sys, time
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
DISC = Path.home() / "projects/skiesrebuilt-direct/Skies of Arcadia Legends (USA).rvz"
FONT = Path.home() / "projects/skies-eternal/font_western.bin"

def cpu_seconds(text):
    m = re.match(r"(?:(\d+):)?(\d+)(?:\.(\d+))?", text)
    return int(m[1] or 0) * 60 + int(m[2]) + float("0." + (m[3] or "0"))

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--frames", type=int, default=35000)
    a = ap.parse_args()
    out = Path(a.out); out.mkdir(parents=True, exist_ok=True)
    session = next(s for s in json.loads((REPO / "tools/regress/sessions.json").read_text())["sessions"] if s["name"] == "opening")
    card = out / "card"; card.mkdir(exist_ok=True)
    for f in card.iterdir(): f.unlink()
    cheat = out / "cheat.txt"
    cheat.write_text("".join(Path(c.replace("{repo}", str(REPO))).read_text() + "\n" for c in session["cheat"]))
    rng = out / "rng.txt"
    if rng.exists(): rng.unlink()
    press = Path(session["press"].replace("{repo}", str(REPO))).read_text().strip()
    args = ["--disc", str(DISC), "--font", str(FONT), "--fast", "--mute", "--card-dir", str(card), "--cheat", str(cheat),
            "--trace-rng", str(rng), "--frames", str(a.frames), "--press", press]
    cmd = [sys.executable, str(REPO / "tools/run/run.py"), "--build", a.build, "--name", "vita-tickcpu",
           "--log", str(out / "run.log"), "--timeout", "1800", "--"] + args
    wrapper = subprocess.Popen(cmd, stdout=open(out / "run.out", "w"), stderr=subprocess.STDOUT)
    pid = None
    t0 = time.monotonic()
    samples = []
    last_field = -1
    while wrapper.poll() is None:
        if pid is None:
            r = subprocess.run(["pgrep", "-P", str(wrapper.pid)], capture_output=True, text=True).stdout.split()
            pid = int(r[0]) if r else None
            time.sleep(0.05); continue
        ps = subprocess.run(["ps", "-M", "-p", str(pid)], capture_output=True, text=True).stdout.splitlines()
        if len(ps) < 2:
            time.sleep(0.05); continue
        # The first thread is the main thread: USER PID TT %CPU STAT PRI STIME UTIME COMMAND...
        cols = ps[1].split()
        main_cpu = cpu_seconds(cols[6]) + cpu_seconds(cols[7]) if len(cols) >= 8 else None
        rus = subprocess.run([str(Path(__file__).parent.parent / "build/rus"), str(pid)], capture_output=True, text=True).stdout.split()
        if len(rus) < 5:
            time.sleep(0.05); continue
        instructions, cycles, all_cpu = int(rus[1]), int(rus[2]), float(rus[3]) + float(rus[4])
        try:
            with open(rng, "rb") as f:
                f.seek(max(0, os.path.getsize(rng) - 64)); tail = f.read().decode().strip().splitlines()
            field = int(tail[-1].split()[0])
        except Exception:
            field = -1
        if field != last_field and main_cpu is not None:
            samples.append((field, main_cpu, time.monotonic() - t0, instructions, cycles, all_cpu))
            last_field = field
        time.sleep(0.02)
    (out / "samples.txt").write_text("".join(f"{f} {c:.3f} {w:.2f} {i} {y} {a:.3f}\n" for f, c, w, i, y, a in samples))
    print(f"{len(samples)} samples; exit {wrapper.returncode}")

main()
