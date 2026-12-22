#!/usr/bin/env python3
"""Runs the frame player on the real Vita from this Mac and reports on it.

  vita.py run [--no-build] [--no-send]   build, send, start, wait, fetch, compare with the last run
  vita.py status                         what answers on the Vita
  vita.py compare [RUN [RUN]]            two earlier runs side by side (default: the last two)

VITA_IP, or the address in build/vita-gles/vita-ip.txt, names the Vita. With the vitacompanion plugin on it (files on port 1337,
commands on 1338) nobody has to touch it. With only VitaShell's FTP server, `run` sends the app,
then waits for a person to start it and turn FTP on again.
Runs are kept in build/vita-gles/runs: the game's pictures, so never in git.
"""
import ftplib
import io
import os
import pathlib
import re
import shutil
import socket
import subprocess
import sys
import time

KEPT_IP = pathlib.Path(__file__).resolve().parents[2] / "build/vita-gles/vita-ip.txt"
HOST = os.environ.get("VITA_IP") or (KEPT_IP.read_text().strip() if KEPT_IP.exists() else "vita.local")
FILES, COMMANDS = int(os.environ.get("VITA_FTP", 1337)), int(os.environ.get("VITA_CMD", 1338))
TITLE = "SKYP00005"
DATA = "ux0:/data/skies-vita"
HERE = pathlib.Path(__file__).resolve().parent
BUILD = HERE.parents[1] / "build/vita-gles"
RUNS = pathlib.Path(os.environ.get("VITA_RUNS", BUILD / "runs"))
LIMIT = 240  # seconds a run may take


def is_open(port):
    try:
        socket.create_connection((HOST, port), 3).close()
        return True
    except OSError:
        return False


def command(text):
    with socket.create_connection((HOST, COMMANDS), 5) as s:
        s.sendall(text.encode() + b"\n")
        s.settimeout(3)
        try:
            return s.recv(4096).decode(errors="replace").strip()
        except socket.timeout:
            return ""


def files():
    ftp = ftplib.FTP()
    ftp.connect(HOST, FILES, 45)  # its Wi-Fi can stall for many seconds
    ftp.login()
    return ftp


def get(path):
    """A file's bytes, or None when it is missing, busy or out of reach."""
    out = io.BytesIO()
    try:
        ftp = files()
        ftp.retrbinary("RETR " + path, out.write)
        ftp.close()
        return out.getvalue()
    except (OSError, EOFError, ftplib.Error):
        return None


def put(local, path):
    data = pathlib.Path(local).read_bytes()
    for _ in range(3):
        try:
            ftp = files()
            ftp.storbinary("STOR " + path, io.BytesIO(data))
            ftp.close()
        except (OSError, EOFError, ftplib.Error) as error:
            print(f"sending {path}: {error}; again", flush=True)
            time.sleep(3)
            continue
        if get(path) == data:
            return
    sys.exit(f"{path} did not arrive whole")


def names(folder):
    lines = []
    try:
        ftp = files()
        ftp.cwd(folder)
        ftp.retrlines("LIST", lines.append)
        ftp.close()
    except (OSError, EOFError, ftplib.Error):
        return None
    return [line.split(None, 8)[-1] for line in lines if line.strip()]


def dumps():
    found = names("ux0:/data")
    return None if found is None else {n for n in found if n.startswith("psp2core") and n.endswith(".psp2dmp")}


def parse(text):
    """{frame: (whole, GL, own)} in ms."""
    rows, name = {}, None
    for line in text.splitlines():
        m = re.match(r"(\S+)\.gxr: first play", line)
        if m:
            name = m[1]
            rows[name] = None
        m = re.search(r": ([\d.]+) ms a frame.*GL ([\d.]+) and gxr's own ([\d.]+)", line)
        if m and name:
            rows[name] = tuple(float(v) for v in m.groups())
    return rows


def report(folder, before=None):
    new = parse((folder / "results.txt").read_text(errors="replace"))
    old = parse((before / "results.txt").read_text(errors="replace")) if before else {}
    print(f"{'frame':<18}{'ms':>7}{'fps':>7}{'GL':>7}{'own':>7}" + (f"{'was ms':>9}{'change':>9}" if before else ""))
    for name in sorted(new):
        row = new[name]
        if row is None:
            print(f"{name:<18}   started, no timing: the app stopped here")
            continue
        was = old.get(name)
        print(f"{name:<18}{row[0]:>7.1f}{1000 / row[0]:>7.1f}{row[1]:>7.1f}{row[2]:>7.1f}"
              + (f"{was[0]:>9.1f}{(row[0] / was[0] - 1) * 100:>+8.0f}%" if was else ""))
    print(f"slowest: {max((r[0] for r in new.values() if r), default=0):.1f} ms; the budget for 30 fps is 33.3 ms")


def runs():
    return sorted(p for p in RUNS.glob("*") if (p / "results.txt").is_file()) if RUNS.is_dir() else []


def run(options):
    remote = is_open(COMMANDS)
    if not is_open(FILES):
        sys.exit(f"no file server on {HOST}:{FILES}. Is the Vita awake, and FTP on?")
    if "--no-build" not in options:
        env = dict(os.environ, VITASDK=str(pathlib.Path.home() / "vitasdk"))
        env["PATH"] = env["VITASDK"] + "/bin:" + env["PATH"]
        subprocess.run(["cmake", "--build", BUILD / "app"], check=True, env=env, stdout=subprocess.DEVNULL)
    if remote:
        command(f"quit {TITLE}")  # a running program's file can't be replaced
        time.sleep(1)
    if "--no-send" not in options:
        put(BUILD / "app/eboot.bin", f"ux0:/app/{TITLE}/eboot.bin")
        print("sent the app")
    old_dumps, old_results = dumps() or set(), get(f"{DATA}/results.txt")
    started = time.time()
    if remote:
        print("starting it:", command(f"screen on; launch {TITLE}") or "no answer")
    else:
        print("start Skies Vita Frames on the Vita, then turn FTP on again in VitaShell; waiting")
    text, crash = None, set()
    while time.time() - started < (LIMIT if remote else 12 * 3600):
        time.sleep(5)  # seldom: reading takes time from the app being measured
        if not is_open(FILES):
            continue
        crash = (dumps() or old_dumps) - old_dumps
        data = get(f"{DATA}/results.txt")
        if data and data != old_results:
            text = data.decode(errors="replace")
            if "\ndone" in text:
                break
        if crash or (text and not remote):  # FTP back by hand means the app is over
            break
    if text is None and not crash:
        sys.exit("no new results: the app never started or wrote nothing")
    before = (runs() or [None])[-1]
    folder = RUNS / time.strftime("%Y%m%d-%H%M%S")
    (folder / "shots").mkdir(parents=True)
    (folder / "results.txt").write_text(text or "")
    (folder / "log.txt").write_bytes(get(f"{DATA}/log.txt") or b"")
    shutil.copy(BUILD / "app/frames", folder / "frames.elf")  # what a crash dump of this run needs
    drawn = set(parse(text or ""))
    for name in names(f"{DATA}/shots") or []:
        if name.endswith(".gxr.ppm") and name[:-8] in drawn:  # not an older run's
            (folder / "shots" / name).write_bytes(get(f"{DATA}/shots/{name}") or b"")
    finished = "\ndone" in (text or "")
    print("finished" if finished else "CRASHED" if crash else "STOPPED before the end, with no crash dump")
    report(folder, before)
    errors = sorted(set(re.findall(r"GL error.*", text or "")))
    print("\n".join(errors))
    for name in crash:
        (folder / "crash.psp2dmp").write_bytes(get(f"ux0:/data/{name}") or b"")
        subprocess.run([sys.executable, HERE / "core.py", folder / "crash.psp2dmp", folder / "frames.elf"])
    if any((folder / "shots").iterdir()):
        subprocess.run([sys.executable, HERE / "shots.py", folder / "shots", folder / "pictures.png"])
    print("kept in", folder)
    return 0 if finished and not crash else 1


def main():
    what = sys.argv[1] if len(sys.argv) > 1 else ""
    if what == "run":
        return run(sys.argv[2:])
    if what == "status":
        print(f"{HOST}: files {'yes' if is_open(FILES) else 'no'}, commands {'yes' if is_open(COMMANDS) else 'no'}")
        return 0
    if what == "compare":
        chosen = [RUNS / n for n in sys.argv[2:]] or runs()[-2:]
        report(chosen[-1], chosen[0] if len(chosen) > 1 else None)
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.stdout.reconfigure(line_buffering=True)
    sys.exit(main())
