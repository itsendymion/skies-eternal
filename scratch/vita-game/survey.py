#!/usr/bin/env python3
"""Compiles the game's sources for the Vita (32-bit ARM) and sorts what fails.

  survey.py [--widened] [--asserts] [FOLDER ...]   default: game engine musyx sdk formats host
      --asserts   keeps the 64-bit layout assertions on
      --widened   the copy widen.py made, with 8-byte pointer fields
Objects and the full messages go to build/vita-game.
"""
import collections, concurrent.futures, os, re, subprocess, sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
CLANG = "/opt/homebrew/opt/llvm/bin/clang"
SDK = Path(os.environ.get("VITASDK", Path.home() / "vitasdk"))
OUT = REPO / "build/vita-game"
args = sys.argv[1:]
ROOT = OUT / "src" if "--widened" in args else REPO / "src"
asserts = "--asserts" in args
folders = [a for a in args if not a.startswith("--")] or ["game", "engine", "musyx", "sdk", "formats", "host"]
resources = subprocess.run([CLANG, "-print-resource-dir"], capture_output=True, text=True).stdout.strip()
BASE = [CLANG, "--target=armv7a-none-eabihf", "-mcpu=cortex-a9", "-mfpu=neon", "-mfloat-abi=hard", "-mthumb", "-fno-short-enums",
        "-ffreestanding", "-nostdinc", "-isystem", SDK / "arm-vita-eabi/include", "-isystem", resources + "/include", "-D__vita__",
        "-O2", "-g", "-std=gnu99", "-fsigned-char", "-fno-strict-aliasing", "-fwrapv", "-fno-builtin", "-fno-common",
        "-ftrivial-auto-var-init=zero", "-ffp-contract=off", "-ferror-limit=0", "-Wno-everything",
        "-Wno-error=implicit-function-declaration", "-Wno-error=int-conversion", "-Wno-error=incompatible-pointer-types",
        "-Wno-error=incompatible-function-pointer-types", "-Wno-error=return-type"]
BASE += [f"-ffile-prefix-map={REPO}/="]  # an app says nothing about the folder it was built in
EXACT = bool(os.environ.get("VITA_EXACT"))  # the Mac's numbers to the bit (README, "An exact build")
SOFT_FMA = os.environ.get("VITA_EXACT") == "soft"  # for the real Vita: link.py makes each fused multiply-add a call to fmaf
if EXACT and not SOFT_FMA:  # VFPv4 fuses the multiply-adds the Mac fuses; the Vita's Cortex-A9 has no fused multiply-add and
    BASE[BASE.index("-mfpu=neon")] = "-mfpu=neon-vfpv4"  # stops at the instruction (emulator only: play.py refuses this build)
if EXACT:
    BASE += ["-DVITA_EXACT"]  # aurora's matrix product, not platform/mtx_neon.c's
if os.environ.get("VITA_PROFILE"):  # see platform/profile.c
    BASE += ["-finstrument-functions-after-inlining"]
if os.environ.get("VITA_LTO", "1") != "0":  # link.py makes one object of them all
    BASE += ["-flto"]
text = (REPO / "cmake/SkiesGame.cmake").read_text()


def listed(name):
    m = re.search(r"set\(%s(.*?)\)" % name, text, re.S)
    return {Path(p).name for p in re.findall(r"src/musyx/(fn_[0-9A-F]+\.c)", m.group(1))} if m else set()


V154, V201 = listed("SKIES_MUSYX_154_SOURCES"), listed("SKIES_MUSYX_201_SOURCES")


def flags_of(src, root):
    """The compiler and its flags for a source under root (src/ or the widened copy)."""
    root = Path(root)
    cmd = BASE + [f"-I{root}", f"-I{root}/game/include", f"-I{REPO}/include"]
    if not asserts:
        cmd += ["-include", REPO / "scratch/vita-phase0/audio/shim32.h"]
    part = src.relative_to(root).parts[0]
    if part == "musyx":
        cmd += ["-DSKIES_MUSYX_UNIT"]
        if src.name in V154 | V201:
            version = (1, 5, 4) if src.name in V154 else (2, 0, 1)
            cmd += [f"-DMUSY_VERSION_{k}={v}" for k, v in zip(("MAJOR", "MINOR", "PATCH"), version)]
            cmd += [f"-I{root}/musyx/vendor/src", f"-I{root}/musyx/vendor/include", "-fcommon"]
    if part not in ("game", "engine", "musyx"):
        cmd += [f"-I{REPO}/extern/aurora/include", f"-I{REPO}/extern/aurora/include/dolphin", "-DAURORA", "-DTARGET_PC", "-std=gnu11"]
        cmd += [f"-I{root}/{d}" for d in ("host", "sdk", "formats", "devtools", "features/graphics", "features/logo", "features/cheats",
                                         "features/saves", "features/music", "features/worldmap", "features/scripting",
                                         "features/mapobjects", "features/tables")]
        cmd += ["-isystem", os.environ["SDLDIR"]] if "SDLDIR" in os.environ else []
    if part in ("game", "engine", "musyx"):
        cmd += ["-include", root / "prelude/skies_prelude.h"]
    if part in ("game", "engine") and os.environ.get("VITA_NULL"):  # platform/null_check.c tells of each
        cmd += ["-fsanitize=null", "-fsanitize-minimal-runtime"]
    if part in ("game", "engine") and (OUT / "sound_calls.h").exists():  # sound_calls.py
        cmd += ["-include", OUT / "sound_calls.h"]
        if src.name == "audio_system.c":  # hands MusyX the stream's callback
            cmd += ["-Daudio_stream_transfer_callback=vita_asked_audio_stream_transfer_callback"]
    return cmd


def compile_one(src):
    cmd = flags_of(src, ROOT)
    out = OUT / "obj" / src.relative_to(ROOT).with_suffix(".o")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.unlink(missing_ok=True)
    r = subprocess.run([str(c) for c in cmd + ["-c", src, "-o", out]], capture_output=True, text=True)
    return src, r.returncode, r.stderr


def sources_of(folders, root=REPO / "src"):
    return [s for f in folders for s in sorted((Path(root) / f).rglob("*.c")) if "vendor" not in s.parts]


def main():
    sources = sources_of(folders, ROOT)
    with concurrent.futures.ThreadPoolExecutor(max(2, os.cpu_count() - 4)) as pool:
        results = list(pool.map(compile_one, sources))
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "messages.txt").write_text("".join(f"=== {s.relative_to(REPO)}\n{e}" for s, c, e in results if c))
    kinds, where = collections.Counter(), collections.defaultdict(set)
    for f in folders:
        mine = [r for r in results if r[0].relative_to(ROOT).parts[0] == f]
        print(f"{f:<9}{sum(r[1] == 0 for r in mine):>5} of {len(mine)} compile")
    for s, code, err in results:
        if code:
            for m in re.finditer(r"error: (.*)", err):
                kind = re.sub(r"'[^']*'", "'…'", m[1])
                kinds[kind[:110]] += 1
                where[kind[:110]].add(s.name)
    for kind, n in kinds.most_common(25):
        print(f"{n:>6} in {len(where[kind]):>4} sources: {kind}   e.g. {sorted(where[kind])[0]}")


if __name__ == "__main__":
    main()
