#!/usr/bin/env python3
"""Links the game for the Vita into build/vita-game/app/eboot.bin and game.vpk, from the objects of
survey.py and runtime.py: generates what nothing defines (linkgen.py, as on the Mac), links with
VitaSDK and packages it."""
import json, os, subprocess, sys
from pathlib import Path

sys.argv = [sys.argv[0], "--widened"]
import survey

REPO, OUT, SDK = survey.REPO, survey.OUT, survey.SDK
LLVM = "/opt/homebrew/opt/llvm/bin"
TITLE, NAME = "SKYP00006", "Skies Vita"
STUBS = ["SceCtrl_stub", "SceAudio_stub", "ScePower_stub", "SceSysmem_stub", "SceKernelThreadMgr_stub", "SceLibKernel_stub", "SceIofilemgr_stub",
         "SceProcessmgr_stub", "SceRtc_stub", "SceDisplay_stub", "SceAppMgr_stub", "SceNet_stub", "SceNetCtl_stub", "SceSysmodule_stub"]
# the renderer's: vitaGL and what it stands on
DRAWING = ["vitaGL", "vitashark", "SceShaccCgExt", "mathneon", "taihen_stub", "SceShaccCg_stub", "SceKernelDmacMgr_stub", "SceIme_stub",
           "SceCommonDialog_stub", "SceGxm_stub"]


def run(*command, **options):
    r = subprocess.run([str(c) for c in command], capture_output=True, text=True, **options)
    if r.returncode != 0:
        (OUT / "link-errors.txt").write_text(r.stdout + r.stderr)
        lines = [l for l in (r.stdout + r.stderr).splitlines() if "warning" not in l]
        sys.exit(f"{Path(str(command[0])).name} failed (link-errors.txt):\n" + "\n".join(lines[:40]))
    return r.stdout


def located(text):
    """A call that link-time optimisation inlines must have a source line when its function has one, which an intrinsic's
    call could do without: those get line 0 of their function."""
    import re
    lines, extra, scope = text.split("\n"), [], None
    top = max((int(n) for n in re.findall(r"^!(\d+) = ", text, re.M)), default=0)
    for i, line in enumerate(lines):
        if line.startswith("define "):
            found = re.search(r"!dbg !(\d+)", line)
            scope = found[1] if found else None
        elif scope and ("@vita_fmaf(" in line or "@vita_fmaf4(" in line) and "!dbg" not in line and line.lstrip().startswith(("%", "call", "tail call")):
            top += 1
            extra.append(f"!{top} = !DILocation(line: 0, scope: !{scope})")
            lines[i] = line + f", !dbg !{top}"
    return "\n".join(lines + extra) + "\n"


DRAWING_ONLY = ("/aurora/dolphin/gx/", "/aurora/dolphin/gd/", "/features/graphics/widescreen.o", "/features/worldmap/day_night.o")


def soft_fma(app):
    """Each object's contracted multiply-adds (llvm.fmuladd, which the code generator splits in two without VFPv4) made
    fused ones (llvm.fma, a call to fmaf without VFPv4), as the Mac and the emulator's exact build fuse them, and the
    fmaf that rounds once added."""
    if "-flto" not in survey.BASE:
        sys.exit("VITA_EXACT=soft needs the objects as bitcode (VITA_LTO)")
    folder = app / "fma"
    folder.mkdir(exist_ok=True)
    objects, changed = (app / "all.rsp").read_text().split(), 0
    for i, name in enumerate(objects):
        if Path(name).read_bytes()[:4] != b"BC\xc0\xde":  # assembled, not compiled
            continue
        if os.environ.get("VITA_FMA") == "game" and any(part in name for part in DRAWING_ONLY):
            continue  # drawing's sums move no game state (the math library's do: session 5 parted at frame 5,807 without)
        text = run(f"{LLVM}/llvm-dis", name, "-o", "-")
        if "@llvm.fmuladd." not in text:
            continue
        out = folder / f"{i}.bc"
        if os.environ.get("VITA_FMA_INLINE") or os.environ.get("VITA_FMA") == "double":  # the correct one inlined was
            # slower on the Vita (bridge 55 ms against 48 called)
            text = located(text.replace("llvm.fmuladd.f32", "vita_fmaf").replace("llvm.fmuladd.v4f32", "vita_fmaf4"))  # inlined (platform/fma_soft.c); the summary names it too
        subprocess.run([f"{LLVM}/llvm-as", "-o", out], input=text.replace("llvm.fmuladd.", "llvm.fma."), text=True, check=True)

        objects[i], changed = str(out), changed + 1
    source = Path(__file__).parent / "platform/fma_soft.c"
    double = ["-DFMA_DOUBLE"] * (os.environ.get("VITA_FMA") == "double")
    run(f"{LLVM}/clang", *[a for a in survey.BASE[1:] if a != "-flto"], "-fno-lto", *double, "-c", source, "-o", folder / "fma_soft.o")
    run(f"{LLVM}/clang", *survey.BASE[1:], "-DFMA_INLINE", *double, "-c", source, "-o", folder / "fma_inline.o")
    (app / "all.rsp").write_text("\n".join(objects + [str(folder / "fma_soft.o"), str(folder / "fma_inline.o")]) + "\n")
    print(f"fused multiply-adds: {changed} objects made to call fmaf")


def main():
    app = OUT / "app"
    app.mkdir(exist_ok=True)
    (app / "libraries.txt").write_text("")
    run(sys.executable, REPO / "tools/port/linkgen.py", "--objects", OUT / "objects.txt", "--runtime", OUT / "runtime.txt",
        "--libraries", app / "libraries.txt", "--nm", f"{LLVM}/llvm-nm", "--decomp", REPO / "extern/skiesrebuilt-direct",
        "--retail-data", OUT / "retail_data.json", "--out", app / "skies_link.c", "--report", app / "BOOT.md")
    flags = [a for a in survey.BASE[1:] if a not in ("-std=gnu99",)]
    run(f"{LLVM}/clang", *flags, "-std=gnu11", f"-I{OUT}/src", f"-I{OUT}/src/host", f"-I{OUT}/src/formats", "-c", app / "skies_link.c", "-o", app / "skies_link.o")
    (app / "all.rsp").write_text("\n".join([(OUT / n).read_text() for n in ("objects.txt", "runtime.txt")]) + f"\n{app}/skies_link.o\n")
    if survey.SOFT_FMA and os.environ.get("VITA_FMA") != "split":  # the real Vita's exact build: fused multiply-adds as
        # calls to fmaf (platform/fma_soft.c); VITA_FMA=split leaves them two roundings, to time the rest of the exact build
        soft_fma(app)
    if "-flto" in survey.BASE:  # calls are inlined across the sources; GNU ld then links the one object
        run("/opt/homebrew/opt/lld/bin/ld.lld", "-r", "-m", "armelf", "--lto-O2", "-mllvm", "-mcpu=cortex-a9", f"@{app}/all.rsp", "-o", app / "whole.o")
        # names vitaGL has too: the game's are its own
        run(f"{LLVM}/llvm-objcopy", "--localize-symbol=fog_far", "--localize-symbol=fog_near", app / "whole.o")
        (app / "all.rsp").write_text(f"{app}/whole.o\n")
    # vita-elf-create puts its own data between the code and the next 64 KB; when the code ends too near it, 8 KB more move that on
    (app / "pad.c").write_text('__attribute__((used, section(".rodata.vita_pad"))) const char vita_pad[8192] = {1};\n')
    run(f"{LLVM}/clang", *flags, "-fno-lto", "-c", app / "pad.c", "-o", app / "pad.o")
    for pad in ([], [app / "pad.o", "-Wl,--undefined=vita_pad"]):
        run(SDK / "bin/arm-vita-eabi-g++", "-Wl,-q", "-Wl,--gc-sections", "-Wl,--no-enum-size-warning", "-Wl,-z,nocopyreloc", "-Wl,--wrap=pthread_create", *(f"-Wl,--wrap={n}" for n in ("fprintf", "vfprintf", "snprintf", "vsnprintf", "sceIoOpen", "sceIoClose", "sceIoRead", "sceIoPread", "sceIoWrite", "sceIoPwrite", "sceIoGetstat", "sceIoSyncByFd", "sceGxmSetFragmentTexture")), f"-Wl,-Map,{app}/game.map",
            "-o", app / "game.elf", f"@{app}/all.rsp", *pad, *(f"-l{s}" for s in DRAWING + STUBS), "-Wl,--whole-archive", "-lpthread", "-Wl,--no-whole-archive", "-lm")
        run(SDK / "bin/arm-vita-eabi-strip", "-g", "-o", app / "stripped.elf", app / "game.elf")
        made = subprocess.run([SDK / "bin/vita-elf-create", app / "stripped.elf", app / "game.velf"], capture_output=True, text=True)
        if "segment 1 overlaps" not in made.stdout + made.stderr:
            break
    if made.returncode != 0:
        sys.exit("vita-elf-create failed: " + made.stdout + made.stderr)
    run(SDK / "bin/vita-make-fself", "-c", app / "game.velf", app / "eboot.bin")
    run(SDK / "bin/vita-mksfoex", "-s", "APP_VER=01.00", "-s", f"TITLE_ID={TITLE}", "-d", "ATTRIBUTE2=12", NAME, app / "param.sfo")
    run(SDK / "bin/vita-pack-vpk", "-s", app / "param.sfo", "-b", app / "eboot.bin", app / "game.vpk")
    print(run(SDK / "bin/arm-vita-eabi-size", app / "game.elf"), (app / "game.vpk").stat().st_size)


if __name__ == "__main__":
    main()
