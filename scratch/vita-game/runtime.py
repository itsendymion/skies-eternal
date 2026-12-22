#!/usr/bin/env python3
"""Compiles the port's runtime and aurora's GameCube layer for the Vita, then lists what the whole
game still needs. Run widen.py and `survey.py --widened game engine musyx` first.

The sources are cmake/SkiesLink.cmake's, from the widened copy, and aurora's GX, GD, OS, matrix, AR
and FIFO ones, unchanged. Headers come from the Mac build's _deps and Homebrew's sdl3.
"""
import collections, concurrent.futures, os, re, struct, subprocess, sys
from pathlib import Path

sys.argv = [sys.argv[0], "--widened"] + sys.argv[1:]
from PIL import Image

import survey

REPO, OUT = survey.REPO, survey.OUT
DEPS = REPO / "build/macos-release/_deps"
V = survey.SDK / "arm-vita-eabi/include"
AURORA = REPO / "extern/aurora"
LLVM = "/opt/homebrew/opt/llvm/bin"
HEADERS = ["-include", REPO / "scratch/vita-game/compat/skies_vita.h", f"-I{REPO}/scratch/vita-game/compat", f"-I{REPO}/extern/lua", "-DAURORA", "-DTARGET_PC", "-DAURORA_ENABLE_GX", "-D_GNU_SOURCE", "-DFMT_HEADER_ONLY",
           f"-I{AURORA}/include", f"-I{DEPS}/fmt-src/include", f"-I{DEPS}/xxhash-src", f"-I{DEPS}/tracy-src/public",
           f"-I{DEPS}/dawn_prebuilt-src/include", f"-I{DEPS}/nod_prebuilt-src/include", f"-I{DEPS}/dr_libs-src", f"-I{DEPS}/imgui-src",
           "-idirafter", "/opt/homebrew/include"]
CXX = ["-nostdinc++", "-isystem", V / "c++/15.2.0", "-isystem", V / "c++/15.2.0/arm-vita-eabi", "-std=c++20"]
TARGET = [a for a in survey.BASE[1:] if a not in ("-ffreestanding", "-std=gnu99", "-fno-builtin")]
if survey.EXACT:  # the Mac builds aurora and its own runtime with clang's default, which fuses a * b + c
    TARGET[TARGET.index("-ffp-contract=off")] = "-ffp-contract=on"
GENERATED = ["free_font_bin", "region_maps", "skies_version", "bundled_mods"]
PLATFORM = REPO / "scratch/vita-game/platform"
GXR = REPO / "scratch/vita-gles"
LEFT_OUT = {"launcher.cpp", "launcher_ui.cpp", "launcher_model.cpp", "release_notes.cpp", "dc_import.cpp", "write_barrier.c",
            # Looks that draw through aurora's WebGPU renderer, and overlays drawn with ImGui
            "bloom.cpp", "painterly.cpp", "psx.cpp", "god_rays.cpp", "real_clouds.cpp", "bump_map.cpp", "cel_shade.cpp", "stars.cpp",
            "shader_notice.cpp", "texture_pack.cpp", "trace_2d.cpp", "capture.cpp", "gx_copy.cpp", "title_logo.cpp",
            "live_battle_hud.cpp", "dialogue_log.cpp", "fast_forward.cpp", "spell_skip.cpp", "frame_rate.c",
            "audio_output.c"}
FOLDERS = ["host", "sdk", "formats", "devtools", "features/graphics", "features/logo", "features/cheats", "features/saves",
           "features/music", "features/worldmap", "features/scripting", "features/mapobjects", "features/tables",
           "features/effects"]


def port_sources():
    """The port's own sources of this build, relative to src/."""
    listed = re.search(r"add_library\(skies_runtime OBJECT(.*?)\)", (REPO / "cmake/SkiesLink.cmake").read_text(), re.S)[1].split()
    scripting = (REPO / "cmake/SkiesScripting.cmake").read_text()
    for library in ("skies_scripting", "skies_tables", "skies_effects"):
        listed += re.search(r"add_library\(%s STATIC(.*?)\)" % library, scripting, re.S)[1].split()
    found = [s[4:] for s in listed if s.startswith("src/") and Path(s).name not in LEFT_OUT]
    return list(dict.fromkeys(found + ["app/main.c"]))


def includes(root):
    return [f"-I{root}"] + [f"-I{root}/{d}" for d in FOLDERS]


def command(cxx, extra):
    cmd = [f"{LLVM}/clang++" if cxx else f"{LLVM}/clang"] + [a for a in TARGET] + (CXX if cxx else ["-std=gnu11"]) + extra + HEADERS
    if cxx:  # the C++ headers must come before the C ones
        at = cmd.index("-isystem")
        cmd = cmd[:at] + CXX[:5] + cmd[at:]
    if os.environ.get("VITA_PROFILE"):
        cmd.append("-finstrument-functions-after-inlining")
    return [str(c) for c in cmd]


def compile_one(job):
    src, out, extra = job
    cmd = command(src.suffix == ".cpp", extra)
    if os.environ.get("VITA_PROFILE") and src.name in os.environ.get("VITA_PROFILE_INLINED", "").split(","):
        cmd += ["-finstrument-functions"]  # each inlined function under its own name
    out.parent.mkdir(parents=True, exist_ok=True)
    out.unlink(missing_ok=True)
    r = subprocess.run([str(c) for c in cmd + ["-c", src, "-o", out]], capture_output=True, text=True)
    return src, r.returncode, r.stderr


def extracted():
    """Parts of aurora sources whose other parts need its WebGPU renderer, as sources of their own."""
    folder = OUT / "platform"
    folder.mkdir(parents=True, exist_ok=True)
    copies = (AURORA / "lib/dolphin/gx/GXFrameBuffer.cpp").read_text()
    (folder / "gx_frame.cpp").write_text('#include "gx.hpp"\n#include "__gx.h"\n' + copies[copies.index('extern "C" {'):])
    pad = (AURORA / "lib/dolphin/pad/pad.cpp").read_text()
    region = pad.index("struct PADCLampRegion")
    clamp = pad.index("void ClampTrigger(")
    (folder / "pad_clamp.cpp").write_text("#include <dolphin/pad.h>\n#include <cmath>\n#include <cstdint>\n"
                                          + pad[region:pad.index("};", pad.index("ClampRegion{")) + 2] + "\n"
                                          + pad[clamp:pad.index("void PADClampCircle(")])
    (folder / "xxhash.c").write_text("#undef XXH_INLINE_ALL\n#define XXH_STATIC_LINKING_ONLY\n#define XXH_IMPLEMENTATION\n#include <xxhash.h>\n")
    logo = Image.open(REPO / "assets/title/eternal-logo.png").convert("RGBA")  # platform/title_logo.c
    logo = logo.resize((520, round(520 * logo.height / logo.width)), Image.LANCZOS)
    (folder / "title_logo.rgba").write_bytes(logo.tobytes())
    (folder / "title_logo_art.s").write_text(".section .rodata\n.global vita_title_logo, vita_title_logo_size\n.balign 32\nvita_title_logo:\n"
                                             f'.incbin "{folder}/title_logo.rgba"\n.balign 4\nvita_title_logo_size:\n.short {logo.width}, {logo.height}\n')
    # The opening movie's logo (src/features/logo/intro_logo.cpp): its pictures at a quarter of the size, which is what the
    # Vita's screen shows, decoded, in one file the installer brings (bubble.py) and title_logo.c reads. Their symbols are numbers.
    art = [("skies_eternal_logo_png", Image.open(REPO / "assets/title/eternal-logo.png"), 4)] + [
        (f"skies_intro_{n}_png", Image.open(REPO / f"assets/title/intro/{n}.png"), shrink)
        for n, shrink in (("pieces", 4), ("flight", 4), ("silhouettes", 4), ("edges", 4), ("outline", 2), ("mask", 1))]
    heads, bodies, start, symbols = [], [], 8 + 12 * len(art), ".section .rodata\n.balign 4\n"
    for i, (name, picture, shrink) in enumerate(art):
        picture = picture.convert("RGBA").reduce(shrink)
        heads.append(struct.pack("<3I", picture.width, picture.height, start))
        bodies.append(picture.tobytes())
        start += len(bodies[-1])
        symbols += f".global {name}, {name}_size\n{name}:\n.ascii \"ART{i}\"\n{name}_size:\n.long 4\n"
    (folder / "intro.bin").write_bytes(b"ART1" + struct.pack("<I", len(art)) + b"".join(heads) + b"".join(bodies))
    (folder / "intro_logo_art.s").write_text(symbols)
    return [folder / n for n in ("gx_frame.cpp", "pad_clamp.cpp", "xxhash.c", "title_logo_art.s", "intro_logo_art.s")]


def symbols(objects):
    used, defined = collections.defaultdict(set), set()
    out = subprocess.run([f"{LLVM}/llvm-nm", "-A"] + [str(o) for o in objects], capture_output=True, text=True).stdout
    for m in re.finditer(r"^(.*?\.o):\s+(?:[0-9a-f]+ )?\s*([A-Za-z]) (\S+)$", out, re.M):
        if m[2] in "Uw":
            used[m[3]].add(Path(m[1]).stem)
        elif m[2].isupper():
            defined.add(m[3])
    return used, defined


def main():
    link = OUT / "extern"  # the copy's sources name aurora's headers as ../../extern
    if not link.is_symlink():
        link.symlink_to("../../extern")
    inc = includes(survey.ROOT)
    waits = ["-include", OUT / "sound_calls.h"]  # sound_calls.py
    jobs = [(survey.ROOT / s, (OUT / "runtime" / s).with_suffix(".o"), inc + waits * s.startswith("features/")) for s in port_sources()]
    scripting = (REPO / "cmake/SkiesScripting.cmake").read_text()
    lua = re.search(r"set\(_skies_lua_sources(.*?)\)", scripting, re.S)[1].split()
    jobs += [(REPO / "extern/lua" / s, (OUT / "lua" / s).with_suffix(".o"), []) for s in lua]
    (OUT / "generated").mkdir(parents=True, exist_ok=True)
    for name in GENERATED:
        # The bundled mods' table has pointers: in 8 bytes each, as widen.py makes them in the source that reads it.
        text = (REPO / "build/macos-release/generated" / f"{name}.c").read_text()
        text = re.sub(r"^    (const (?:unsigned )?char \*)(\w+);$", r"    union { \1\2; unsigned long long \2_wide; };", text, flags=re.M)
        copy = OUT / "generated" / f"{name}.c"
        if not copy.exists() or copy.read_text() != text:
            copy.write_text(text)
    jobs += [(OUT / "generated" / f"{s}.c", OUT / "generated" / f"{s}.o", inc) for s in GENERATED]
    for pattern in ("dolphin/gx/*.cpp", "dolphin/gd/*.cpp", "dolphin/os/*.cpp", "dolphin/mtx/*.c", "dolphin/AR.cpp", "dolphin/vi/*.cpp",
                    "dolphin/card.cpp", "card/*.cpp", "dolphin/dvd/*.cpp", "gx/fifo.cpp",
                    "io.cpp", "time.cpp", "logging.cpp"):
        # platform/mtx_neon.c has the matrix product
        jobs += [(s, (OUT / "aurora" / s.relative_to(AURORA / "lib")).with_suffix(".o"),
                  [f"-I{AURORA}/lib"] + ["-DC_MTXConcat=C_MTXConcat_plain"] * (s.name == "mtx.c" and not survey.EXACT)
                  + ["-include", PLATFORM / "fast_fifo.hpp"] * (s.suffix == ".cpp" and s.parent.name in ("gx", "gd"))
                  + ["-include", PLATFORM / "local_time.hpp"] * (s.name == "OSTime.cpp")
                  # platform/gx_texture_vita.cpp has it
                  + ["-DGXLoadTexObj=GXLoadTexObj_plain"] * (s.name == "GXTexture.cpp")
                  + [f"-DGXLoad{m}MtxImm=GXLoad{m}MtxImm_plain" for m in ("Pos", "Nrm", "Tex") if s.name == "GXTransform.cpp"])
                 for s in sorted((AURORA / "lib").glob(pattern)) if s.name != "GXFrameBuffer.cpp"]
    lib = [f"-I{AURORA}/lib", f"-I{AURORA}/lib/dolphin/gx", f"-I{PLATFORM}", "-DXXH_INLINE_ALL"]
    jobs += [(s, OUT / "platform" / (s.stem + ".o"), lib) for s in extracted() + sorted(PLATFORM.glob("*.c*")) if s.name != "fma_soft.c"]  # link.py's, not bitcode
    jobs.append((OUT / "sound_calls.s", OUT / "platform/sound_calls.o", []))
    renamed = [f"-D{n}={n}_gl" for n in ("draw_primitive", "draw_strips", "draw_init", "draw_copy", "draw_clear_frame")]  # stream_vita.c has these
    jobs += [(GXR / f"{n}.c", OUT / f"platform/gxr_{n}.o", ["-O3", "-ffast-math"] + renamed * (n == "draw"))
             for n in ("stream", "draw", "texture", "shader")]
    with concurrent.futures.ThreadPoolExecutor(max(2, os.cpu_count() - 4)) as pool:
        results = list(pool.map(compile_one, jobs))
    print(f"{sum(c == 0 for _, c, _ in results)} of {len(results)} runtime sources compile")
    for src, code, err in results:
        if code:
            first = re.search(r"error: (.*)", err)
            print("  ", str(src).replace(str(OUT) + "/", "").replace(str(REPO) + "/", ""), "|", first[1][:120] if first else err[:120])
    objects = [o for d in ("game", "engine", "musyx") for o in (OUT / "obj" / d).rglob("*.o")]
    objects += [out for (_, out, _), (_, code, _) in zip(jobs, results) if code == 0]
    game = len([o for o in objects if (OUT / "obj") in o.parents])
    (OUT / "objects.txt").write_text("".join(f"{o}\n" for o in objects[:game]))
    (OUT / "runtime.txt").write_text("".join(f"{o}\n" for o in objects[game:]))
    used, defined = symbols(objects)
    libraries = [survey.SDK / "arm-vita-eabi/lib" / f"lib{n}.a" for n in ("c", "m", "stdc++", "pthread")]
    libraries += [Path(p) for p in (survey.SDK / "lib/gcc/arm-vita-eabi").rglob("libgcc.a") if "thumb" not in p.parts][:1]
    known = symbols_in(libraries)
    missing = sorted(n for n in used if n not in defined and n not in known)
    retail = [n for n in missing if n.startswith("lbl_") or n in names()]
    rest = [n for n in missing if n not in set(retail)]
    (OUT / "missing.txt").write_text("".join(f"{n}  {' '.join(sorted(used[n])[:4])}\n" for n in rest))
    print(f"missing: {len(retail)} retail data, {len(rest)} others (missing.txt)")
    groups = collections.Counter(re.match(r"(_Z|[A-Z]{2,4}|fn|[a-z]+_?[a-z]*|\w)", n)[0] for n in rest)
    print(groups.most_common(40))


def names():
    import json
    return {r["name"] for r in json.loads((REPO / "config/names.json").read_text())["data"].values()}


def symbols_in(libraries):
    out = subprocess.run([f"{LLVM}/llvm-nm", "--defined-only", "--extern-only"] + [str(p) for p in libraries if p.exists()],
                         capture_output=True, text=True).stdout
    return set(re.findall(r"^[0-9a-f]+ [A-Z] (\S+)$", out, re.M)) | set(re.findall(r"^[0-9a-f]+ [VW] (\S+)$", out, re.M))


if __name__ == "__main__":
    main()
