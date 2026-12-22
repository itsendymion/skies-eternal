#!/usr/bin/env python3
"""Runs the game itself on the real Vita from this Mac.

  play.py disc [FILE]                copy the disc image, or a pack of it (pack.py), there
  play.py run [--seconds N] [--quiet N] [--live] [--whole] [--at "SECONDS COMMAND"]... ARG...
                                     send the app, start it, wait for its end, fetch its files;
                                     --quiet leaves the Vita's card alone for the first N seconds,
                                     --live runs at the game's own speed with sound (or give --fast --pace),
                                     --scripts plays with the Lua scripts, and the mods that scripts/mods/load_order.txt names,
                                     --at sends vitacompanion a command then ("30 press cross; wait 100ms;
                                     release cross", "40 press left-stick 255 128"): real input to the game
  play.py session NAME [ARG...]      a session of the replay suite (sessions.py), on the whole disc: whether the random
                                     numbers and the card match the Mac's, and the time of a frame
  play.py chain [--follow] N... [ARG...]
                                     sessions of the recorded playthrough (whole.py), each from the card the one before
                                     left, compared with the Mac's run (whole/N/mac); --follow keeps each on the Mac's path;
                                     --frames F plays only their beginnings
  play.py shaders                    sends the shaders the emulator has made (sessions.py --draw) and the Vita lacks: each
                                     takes the Vita half a second or more to make, in the middle of the game
  play.py scripts FOLDER             sends a scripts folder (retail/ and mods/, as the port converts them from the disc) to where
                                     the game looks, but for mods/load_order.txt, which would turn a mod on for who plays next
  play.py app                        sends the app as built, unless someone is playing
  play.py rate RUN FROM TO           the frame rate those frames would have at the game's own speed
  play.py times RUN [RUN]            the time of a frame along a run in build/vita-game/runs; two side by side

The app goes into the frame player's place on the Vita (SKYP00005), which is installed already;
`vita.py run` puts that one back. ARG goes to the game as on the Mac; "@FILE" sends a file of the Mac's along and passes its place
there. What comes back is in build/vita-game/runs/N, which never goes in git.
"""
import io
import json
import pathlib
import re
import shutil
import subprocess
import sys
import threading
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "vita-gles"))
import vita  # noqa: E402  (the frame player's harness: files and commands)

BUILD = pathlib.Path(__file__).resolve().parents[2] / "build/vita-game"
DATA = "ux0:/data/skies-game"
TITLE = vita.TITLE
CARD = DATA + "/card"


def folder(path):
    ftp = vita.files()
    try:
        ftp.mkd(path)
    except vita.ftplib.Error:
        pass
    ftp.close()


def size(path):
    ftp = vita.files()
    try:
        ftp.voidcmd("TYPE I")
        return ftp.size(path)
    except (vita.ftplib.Error, OSError):
        return None
    finally:
        ftp.close()


def disc(name="disc.pack"):
    iso = BUILD / name
    folder(DATA)
    began, sent, shown = time.time(), 0, 0

    def count(block):
        nonlocal sent, shown
        sent += len(block)
        if sent - shown > 5e6:
            shown = sent
            print(f"{sent / 1e6:.0f} MB, {sent / 1e3 / (time.time() - began):.0f} KB/s", flush=True)

    ftp = vita.files()
    with open(iso, "rb") as f:
        ftp.storbinary(f"STOR {DATA}/{name}", f, 1 << 16, count)
    ftp.close()
    print(f"sent in {time.time() - began:.0f} s; {size(DATA + '/' + name)} of {iso.stat().st_size} bytes are there", flush=True)


LOW = 20  # percent of the battery a run stops under


def status(text):
    """The game's own timing lines, and anything it complained of."""
    return [line for line in text.splitlines() if re.match(r"frames to|battery|\[ERROR|\[FATAL|the disc pack|starting|clocks|  waited|  drawn|  speakers|kept |  showing|gxr", line)]


def probe():
    """The threads' state from the game itself (platform/probe.c), or why there is none."""
    try:
        with vita.socket.create_connection((vita.HOST, 1339), 5) as s:
            return s.recv(4096).decode(errors="replace").strip()
    except OSError as error:
        return error


def write_test():
    began = time.time()
    try:
        ftp = vita.files()
        ftp.storbinary(f"STOR {DATA}/test.txt", io.BytesIO(b"x" * 4096))
        ftp.close()
        return f"in {time.time() - began:.1f} s"
    except (OSError, EOFError, vita.ftplib.Error) as error:
        return error


def played():
    """Whether the game runs there as started from the home screen: its log grows every ten seconds."""
    text = vita.get(DATA + "/errors.txt") or b""
    if b"someone is playing" not in text:
        return False
    time.sleep(15)
    return size(DATA + "/errors.txt") != len(text)


def run(args):
    seconds, send, quiet, live, whole, scripted, presses = 600, True, 0, False, False, False, []
    while args and args[0] in ("--seconds", "--no-send", "--quiet", "--live", "--whole", "--scripts", "--at"):
        option = args.pop(0)
        if option == "--no-send":
            send = False
        elif option == "--live":
            live = True
        elif option == "--whole":  # disc-whole.pack, past the opening
            whole = True
        elif option == "--scripts":
            scripted = True
        elif option == "--at":
            when, command = args.pop(0).split(" ", 1)
            presses.append((float(when), command))
        elif option == "--quiet":
            quiet = int(args.pop(0))
        else:
            seconds = int(args.pop(0))
    if played():
        sys.exit("someone is playing on the Vita: nothing sent")
    vita.command(f"quit {TITLE}")
    time.sleep(1)
    if send:
        refuse_fused()
        vita.put(BUILD / "app/eboot.bin", f"ux0:/app/{TITLE}/eboot.bin")
        print("sent the app", flush=True)
    lines = ["--disc", DATA + ("/disc-whole.pack" if whole else "/disc.pack")] + ["--no-scripts"] * (not scripted) + ["--fast", "--mute"] * (not live) + ["--card-dir", CARD] * ("--card-dir" not in args) + ["--trace-rng", DATA + "/rng.txt"]
    for arg in args:
        if arg.startswith("@"):
            path = pathlib.Path(arg[1:])
            vita.put(path, f"{DATA}/{path.name}")
            arg = f"{DATA}/{path.name}"
        lines.append(arg)
    folder(CARD)
    (BUILD / "arguments.txt").write_text("\n".join(lines) + "\n")
    vita.put(BUILD / "arguments.txt", DATA + "/arguments.txt")
    ftp = vita.files()
    # with the pictures asked for, or a run that stops early returns the last one's
    shots = [f"shot_{n}.ppm" for a in args if a.startswith("env VITA_SHOTS=") for n in a.split("=", 1)[1].split(",")]
    for name in ["ended.txt", "errors.txt", "output.txt", "frames.txt", "rng.txt", "profile.txt", "watch.txt", "played.raw", "pad.txt"] + shots:
        try:
            ftp.delete(f"{DATA}/{name}")
        except vita.ftplib.Error:
            pass
    ftp.close()
    old = vita.dumps() or set()
    print("starting it:", vita.command(f"screen on; launch {TITLE}") or "no answer", flush=True)
    began, shown, crash = time.time(), 0, set()

    def press():
        for when, command in sorted(presses):
            time.sleep(max(0, began + when - time.time()))
            answer = vita.command(command)
            if answer is None or "Error" in answer:
                print(f"{command}: {answer}", flush=True)

    threading.Thread(target=press, daemon=True).start()
    before, still = None, []
    time.sleep(quiet)
    while time.time() - began < seconds:
        time.sleep(15)  # seldom: the file server takes time from the game
        crash = (vita.dumps() or old) - old
        text = (vita.get(DATA + "/errors.txt") or b"").decode(errors="replace")
        if "someone is playing" in text:  # closed the run and opened the game: theirs now
            sys.exit("someone is playing on the Vita: the run is over, and the game is left to them")
        battery = re.findall(r"^battery (\d+)%", text, re.M)
        if battery and int(battery[-1]) < LOW:  # hours of runs drained it on 2026-12-16, on a dock's power
            vita.command(f"quit {TITLE}")
            sys.exit(f"Error: the battery is at {battery[-1]}%: stopped")
        for line in status(text)[shown:]:
            print(line[:200], flush=True)
        shown = len(status(text))
        if crash or vita.get(DATA + "/ended.txt"):
            break
        now = {n: size(f"{DATA}/{n}") for n in ("watch.txt", "rng.txt")}
        if now == before:
            still.append(f"still at {time.time() - began:.0f} s {now}; it says: {probe()} | a file of mine is written: {write_test()}")
            print(still[-1], flush=True)
            if len(still) == 2:
                sys.exit("left as it is, to be looked at")
        before = now
    out = BUILD / "runs" / time.strftime("%Y%m%d-%H%M%S")
    out.mkdir(parents=True)
    shutil.copy(BUILD / "app/game.elf", out)
    if still:
        (out / "still.txt").write_text("\n".join(still) + "\n")
    for name in ("errors.txt", "output.txt", "frames.txt", "rng.txt", "profile.txt", "watch.txt", "pad.txt"):
        (out / name).write_bytes(vita.get(f"{DATA}/{name}") or b"")
    heard = vita.get(f"{DATA}/played.raw")
    if heard:
        (out / "played.raw").write_bytes(heard)
    for number in re.findall(r"\d+", " ".join(a for a in args if a.startswith("env VITA_SHOTS="))):
        picture = vita.get(f"{DATA}/shot_{number}.ppm")
        if picture:
            (out / f"shot_{number}.ppm").write_bytes(picture)
    for name in crash:
        (out / "crash.psp2dmp").write_bytes(vita.get(f"ux0:/data/{name}") or b"")
        subprocess.run([sys.executable, vita.HERE / "core.py", out / "crash.psp2dmp", out / "game.elf"])
    if b"someone is playing" not in (vita.get(DATA + "/errors.txt") or b""):
        vita.command(f"quit {TITLE}")
    print("CRASHED" if crash else "over", "after", round(time.time() - began), "s; kept in", out, flush=True)
    return out


def session(name, extra, found=None, mac=None):
    import sessions
    found = found or next(s for s in json.loads((sessions.REPO / "tools/regress/sessions.json").read_text())["sessions"] if s["name"] == name)
    mac = mac or BUILD / "sessions" / name / "mac"
    stage, place = BUILD / "stage", DATA + "/session"
    shutil.rmtree(stage, ignore_errors=True)
    args = sessions.arguments(found, stage, place, None)
    for given in ("--no-scripts", "--fast", "--mute"):  # run's own
        args.remove(given)
    at = args.index("--trace-rng")
    del args[at:at + 2]
    if "--frames" in extra:  # only the beginning of it
        at = extra.index("--frames")
        found["frames"] = int(extra[at + 1])
        args[args.index("--frames") + 1] = extra[at + 1]
        extra = extra[:at] + extra[at + 2:]
    files = [f for f in sorted(stage.rglob("*")) if f.is_file()]
    # the card's folders always: a session that begins with an empty card has none of its own, and played on the last one's saves
    folders = {place, f"{place}/card", f"{place}/card/USA", f"{place}/card/USA/Card A"}
    for at in sorted(folders | {f"{place}/{f.relative_to(stage)}" for f in stage.rglob("*") if f.is_dir()}):
        folder(at)
        ftp = vita.files()
        for old in vita.names(at) or []:
            if old.endswith(".gci"):
                ftp.delete(f"{at}/{old}")
        ftp.close()
    for f in files:
        vita.put(f, f"{place}/{f.relative_to(stage)}")
    scripted = ["--scripts"] * ("--scripts" in extra)
    out = run(["--seconds", str(max(7200, found["frames"] // 12)), "--quiet", "30", "--whole"] + scripted + args + [a for a in extra if a != "--scripts"])
    if "--trace-pos" in args:  # the places, for a session that traces them
        (out / "pos.txt").write_bytes(vita.get(args[args.index("--trace-pos") + 1]) or b"")
    for f in sorted((mac / "card").rglob("*.gci")):
        here = out / f.relative_to(mac)
        here.parent.mkdir(parents=True, exist_ok=True)
        here.write_bytes(vita.get(f"{place}/{here.relative_to(out)}") or b"")
    said = "; ".join(sessions.compare(mac, out, found["frames"]))
    print(f"{name}: {said}")
    times([out])
    return said


def stay_awake(seconds):
    """The app held awake for `seconds`, less a minute, with the screen off (Auto Standby has no "never", and a
    sleeping Vita drops off the network), then quitting by itself before the next run starts it."""
    (BUILD / "arguments.txt").write_text(f"env VITA_STAY_AWAKE={seconds - 60}\n")
    vita.put(BUILD / "arguments.txt", DATA + "/arguments.txt")
    answer = vita.command(f"launch {TITLE}") or "no answer"
    time.sleep(10)
    return answer + "; " + (vita.command("screen off") or "no answer")


SHOT_EVERY = 4000  # chain: a picture every so many frames on the Vita, compared with the Mac's


def pictures(n, found, out):
    """The Mac's pictures of the frames the Vita took in session N of the playthrough, beside the Vita's: the mean
    difference of each (0 to 255), the worst three in out/pictures.png, Vita above, Mac below."""
    import sessions
    from PIL import Image, ImageChops, ImageStat
    frames = sorted(int(f.stem[5:]) for f in out.glob("shot_*.ppm"))
    if not frames:
        return "no pictures"
    if (BUILD / "pictures-later").exists() and "pictures" not in sys.argv[1:2]:  # the Vita goes on: not to wait for the Mac's turn
        with open(BUILD / "pictures-todo.txt", "a") as todo:
            todo.write(f"{n} {out}\n")
        return f"{len(frames)} pictures to compare (play.py pictures {n} {out.name})"
    place = out / "mac-pictures"
    shutil.rmtree(place, ignore_errors=True)
    args = sessions.arguments(dict(found, frames=frames[-1] + 5), place, str(place), None)
    subprocess.run([sys.executable, sessions.REPO / "tools/run/run.py", "--build", "macos-release", "--name", f"pictures-{n}", "--log", place / "run.log",
                    "--timeout", "7200", "--", "--disc", sessions.disc_of(found, False), "--capture", ",".join(map(str, frames)),
                    "--capture-dir", place] + args, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
    found_diffs = []
    for frame in frames:
        theirs = place / f"frame_{frame}.png"
        if not theirs.exists():
            continue
        b = Image.open(theirs).convert("RGB")
        a = Image.open(out / f"shot_{frame}.ppm").convert("RGB").resize(b.size, Image.BOX)
        found_diffs.append((sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 3, frame, a, b))
    if not found_diffs:
        return "no pictures from the Mac"
    worst = sorted(found_diffs, key=lambda d: -d[0])[:3]
    w, h = 320, 240
    sheet = Image.new("RGB", (w * len(worst), h * 2))
    for i, (_, _, a, b) in enumerate(worst):
        sheet.paste(a.resize((w, h), Image.BOX), (w * i, 0))
        sheet.paste(b.resize((w, h), Image.BOX), (w * i, h))
    sheet.save(out / "pictures.png")
    for f in place.glob("frame_*.png"):
        f.unlink()
    return f"{len(found_diffs)} pictures, worst {worst[0][0]:.1f} at frame {worst[0][1]} (then " + ", ".join(f"{d:.1f} at {f}" for d, f, *_ in worst[1:]) + ")"


def chain(args):
    """Sessions of the recorded playthrough (whole.py) on the real Vita, each from the card the one before left on the
    Mac, compared with the Mac's run in build/vita-game/whole/N/mac; a line each in build/vita-game/vita-chain.txt.
    The Vita has no fused multiply-add, so its numbers part from the Mac's here and there: --follow keeps each on
    the Mac's path (--replay-places with the Mac's places). When the battery stops a run, it waits two hours (the Vita
    charges idle; it drains even on power while the game runs) and plays that session again."""
    import whole
    follow = "--follow" in args
    counted = {i + 1 for i, a in enumerate(args) if a == "--frames"}  # its number is no session's
    names = [a for i, a in enumerate(args) if a.isdigit() and i not in counted]
    extra = [a for i, a in enumerate(args) if a != "--follow" and (not a.isdigit() or i in counted)]
    for n in names:
        found = whole.session_of(n)
        found.update(trace=True, draw=False, actor=False)
        mac = whole.WHOLE / n / "mac"
        began = time.time()
        shots = ",".join(str(f) for f in range(SHOT_EVERY // 2, found["frames"] - 60, SHOT_EVERY))
        while True:
            try:
                said = session(f"whole-{n}", extra + ["--replay-places", f"@{mac / 'pos.txt'}"] * follow + [f"env VITA_SHOTS={shots}"] * bool(shots), found, mac)
                kept = sorted((BUILD / "runs").iterdir())[-1]
                said += "; " + pictures(n, found, kept)
                break
            except SystemExit as stop:  # run's battery stop: the Vita charges idle for an hour, then the session again
                if "battery" not in str(stop):
                    raise
                print(f"{stop}; waiting two hours for it to charge, its screen off:", stay_awake(7200), flush=True)
                time.sleep(7200)
                began = time.time()
            except OSError as lost:  # the Vita off the network (asleep in standby): the session again once it answers
                print(f"the Vita doesn't answer ({lost}); trying again every ten minutes", flush=True)
                while subprocess.run(["ping", "-c", "1", "-t", "3", vita.HOST], stdout=subprocess.DEVNULL).returncode:
                    time.sleep(600)
                began = time.time()
        with open(BUILD / "vita-chain.txt", "a") as results:
            results.write(f"{time.strftime('%Y-%m-%d %H:%M')} session {n}{' --follow' * follow}: {said} ({time.time() - began:.0f} s)\n")


def scripts(source):
    source, sent = pathlib.Path(source), 0
    files = [f for f in sorted(source.rglob("*")) if f.is_file() and f.name != "load_order.txt" and not f.name.startswith(".DS")]
    ftp, place, there = vita.files(), DATA + "/scripts", {}
    for at in [place] + sorted({f"{place}/{p}" for f in files for p in f.relative_to(source).parents if p.name}):
        try:
            ftp.mkd(at)
        except vita.ftplib.Error:
            pass
    ftp.voidcmd("TYPE I")
    for f in files:
        to = f"{place}/{f.relative_to(source)}"
        try:
            if ftp.size(to) == f.stat().st_size:
                continue
        except vita.ftplib.Error:
            pass
        with open(f, "rb") as data:
            ftp.storbinary(f"STOR {to}", data, 1 << 16)
        ftp.voidcmd("TYPE I")
        sent += 1
        if sent % 200 == 0:
            print(f"{sent} of {len(files)} sent", flush=True)
    wrong = [f for f in files if ftp.size(f"{place}/{f.relative_to(source)}") != f.stat().st_size]
    ftp.close()
    print(f"sent {sent} of {len(files)} files; {len(wrong)} have another size there")


def refuse_fused():
    """A VITA_EXACT build (survey.py) uses VFPv4's fused multiply-add, which the Vita's Cortex-A9 lacks: emulator only."""
    if "exact=1\n" in (BUILD / "objects-kind.txt").read_text(errors="replace") if (BUILD / "objects-kind.txt").exists() else False:
        sys.exit("this build fuses multiply-adds (VITA_EXACT), which the Vita cannot run: build without it first")


def app():
    if played():
        sys.exit("someone is playing on the Vita: nothing sent")
    vita.command(f"quit {TITLE}")
    time.sleep(1)
    refuse_fused()
    vita.put(BUILD / "app/eboot.bin", f"ux0:/app/{TITLE}/eboot.bin")
    there, here = size(f"ux0:/app/{TITLE}/eboot.bin"), (BUILD / "app/eboot.bin").stat().st_size
    print(f"sent the app: {there} of {here} bytes")


def shaders():
    import sessions
    there = set(vita.names(DATA + "/shaders") or [])
    made = [f for f in sorted((sessions.DATA / "shaders").glob("*.gxp")) if f.name not in there]
    for f in made:
        vita.put(f, f"{DATA}/shaders/{f.name}")
    print(f"sent {len(made)}; {len(set(vita.names(DATA + '/shaders')) & {f.name for f in (sessions.DATA / 'shaders').glob('*.gxp')})} of the emulator's are there")


def rate(run, first, last):
    """By src/host/vi.c: a frame waits for the second field after the last one it waited for, so one a little late takes
    from the next one's time; one more than four fields late starts the count again."""
    field = 1001 / 60
    now = due = start = field * 2
    slow, longest = 0, 0
    frames = [list(map(int, line.split())) for line in (pathlib.Path(run) / "frames.txt").read_text().splitlines()]
    frames = [f for f in frames if first <= f[0] < last]
    for f in frames:
        before = now
        now += (f[1] + f[2]) / 1e3
        due += 2 * field
        if now > due + 4 * field:
            due = now
        now = max(now, due)
        slow += now - before > 2.5 * field
        longest = max(longest, now - before)
    print(f"frames {first} to {last}: {len(frames) * 1e3 / (now - start):.1f} fps, {slow} of {len(frames)} shown a field or more late, the longest {longest:.0f} ms")


def times(runs):
    """A frame's time is the game's and its wait for the reader: the mean of each 300, and how many went over 33.4 ms."""
    rows = [[list(map(int, line.split())) for line in (pathlib.Path(r) / "frames.txt").read_text().splitlines()] for r in runs]
    for at in range(0, min(map(len, rows)), 300):
        said = []
        for one in rows:
            part = one[at:at + 300]
            took = sorted((p[1] + p[2]) / 1e3 for p in part)
            said.append(f"mean {sum(took) / len(took):5.1f}, 90% {took[len(took) * 9 // 10]:5.1f}, over {sum(t > 33.4 for t in took):3d} (game {sum(p[1] for p in part) / len(part) / 1e3:4.1f}, reader {sum(p[3] for p in part) / len(part) / 1e3:4.1f})")
        print(f"{at:6d}: " + " | ".join(said))


if __name__ == "__main__":
    if sys.argv[1:2] == ["disc"]:
        disc(*sys.argv[2:])
    elif sys.argv[1:2] == ["run"]:
        run(sys.argv[2:])
    elif sys.argv[1:2] == ["chain"]:
        chain(sys.argv[2:])
    elif sys.argv[1:2] == ["session"]:
        session(sys.argv[2], sys.argv[3:])
    elif sys.argv[1:2] == ["app"]:
        app()
    elif sys.argv[1:2] == ["scripts"]:
        scripts(sys.argv[2])
    elif sys.argv[1:2] == ["shaders"]:
        shaders()
    elif sys.argv[1:2] == ["rate"]:
        rate(sys.argv[2], int(sys.argv[3]), int(sys.argv[4]))
    elif sys.argv[1:2] == ["pictures"]:  # pictures N RUN...: put off while build/vita-game/pictures-later was there
        import whole
        for name in sys.argv[3:]:
            print(f"session {sys.argv[2]}: {pictures(sys.argv[2], whole.session_of(sys.argv[2]) | {'trace': False, 'draw': False, 'actor': False}, BUILD / 'runs' / name)}", flush=True)
    elif sys.argv[1:2] == ["times"]:
        times(sys.argv[2:])
    else:
        sys.exit(__doc__)
