#!/usr/bin/env python3
"""Compile src/musyx/*.c (and extra sources) with the game code's flags for a target.

    build_musyx.py --target mac|vita --out DIR [--extra file.c ...] [--define X=Y ...]

Reads the MusyX version lists from cmake/SkiesGame.cmake. Prints the object paths.
"""
import argparse, concurrent.futures, os, re, subprocess, sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
CLANG = "/opt/homebrew/opt/llvm/bin/clang"
VITASDK = Path(os.environ.get("VITASDK", Path.home() / "vitasdk"))

def musyx_lists():
    text = (REPO / "cmake/SkiesGame.cmake").read_text()
    def grab(name):
        m = re.search(r"set\(%s(.*?)\)" % name, text, re.S)
        return {Path(p).name for p in re.findall(r"src/musyx/(fn_[0-9A-F]+\.c)", m.group(1))}
    return grab("SKIES_MUSYX_154_SOURCES"), grab("SKIES_MUSYX_201_SOURCES")

def target_flags(target):
    if target == "mac":
        return [CLANG, "-arch", "arm64", "-isysroot", subprocess.run(["xcrun", "--show-sdk-path"], capture_output=True, text=True).stdout.strip()]
    res = subprocess.run([CLANG, "-print-resource-dir"], capture_output=True, text=True).stdout.strip()
    return [CLANG, "--target=armv7a-none-eabihf", "-mcpu=cortex-a9", "-mfpu=neon", "-mfloat-abi=hard", "-mthumb",
            "-fno-short-enums", "-ffreestanding", "-nostdinc", "-isystem", str(VITASDK / "arm-vita-eabi/include"),
            "-isystem", f"{res}/include", "-D__vita__"]

GAME = ["-O2", "-g", "-std=gnu99", "-fsigned-char", "-fno-strict-aliasing", "-fwrapv", "-fno-builtin", "-fno-common",
        "-ftrivial-auto-var-init=zero", "-ffp-contract=off", "-Wno-everything", "-Werror=implicit-function-declaration", "-ferror-limit=0"]

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--target", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--define", action="append", default=[])
    ap.add_argument("--include", action="append", default=[], help="-include files, before the prelude")
    ap.add_argument("--only", action="append", default=[])
    args = ap.parse_args()
    out = Path(args.out); out.mkdir(parents=True, exist_ok=True)
    v154, v201 = musyx_lists()
    base = target_flags(args.target)
    pre = []
    for inc in args.include:
        pre += ["-include", inc]
    pre += ["-include", str(REPO / "src/prelude/skies_prelude.h")]
    jobs = []
    for src in sorted((REPO / "src/musyx").glob("fn_*.c")):
        if args.only and src.name not in args.only:
            continue
        cmd = base + GAME + ["-DSKIES_MUSYX_UNIT", f"-I{REPO}/src/game/include"] + [f"-D{d}" for d in args.define]
        if src.name in v154 or src.name in v201:
            ver = (1, 5, 4) if src.name in v154 else (2, 0, 1)
            cmd += [f"-DMUSY_VERSION_MAJOR={ver[0]}", f"-DMUSY_VERSION_MINOR={ver[1]}", f"-DMUSY_VERSION_PATCH={ver[2]}",
                    f"-I{REPO}/src/musyx/vendor/src", f"-I{REPO}/src/musyx/vendor/include", "-fcommon"]
        cmd += pre + ["-c", str(src), "-o", str(out / (src.stem + ".o"))]
        jobs.append((src, cmd))
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as ex:
        for (src, cmd), r in zip(jobs, ex.map(lambda j: subprocess.run(j[1], capture_output=True, text=True), jobs)):
            if r.returncode:
                failed += 1
                print(f"FAIL {src.name}\n{r.stderr[:2000]}", file=sys.stderr)
    print(f"{len(jobs) - failed}/{len(jobs)} compiled", file=sys.stderr)
    sys.exit(1 if failed else 0)

main()
