#!/usr/bin/env python3
"""The functions of MusyX the game calls, each through a trampoline that first waits for the
sound thread (platform/sound_thread.c).

    sound_calls.py            writes sound_calls.h and sound_calls.s into build/vita-game
    sound_calls.py check      after a build: no other MusyX function or global is used outside MusyX"""
import pathlib, subprocess, sys
CALLS = """fn_8026DB6C fn_8026DB9C fn_8026DBD4 fn_8026DC54 fn_8026DCE4 fn_8026DD4C fn_8026DE24 fn_8026DE58
fn_8026DEB8 fn_8026DFA4 fn_8026EEB0 fn_8026F33C fn_8026F7D8 fn_8026FED4 fn_80270430 fn_80270A98
fn_8027116C fn_802717C4 fn_8027B758 fn_8027BA84 fn_8027BF0C fn_8028134C fn_80281464 fn_802843E8
fn_80285610 fn_8028566C fn_802856C4 fn_80285704 fn_80286A04 fn_80286CC0 fn_80286EC0""".split()
ASKED = ("fn_8026DB6C", "fn_8026DCE4", "fn_8026DD4C")  # sound_thread.c answers or queues these without waiting
REPO = pathlib.Path(__file__).resolve().parents[2]
OUT = REPO / "build/vita-game"


def write():
    header = "".join(f"#define {c} {'vita_asked' if c in ASKED else 'waited'}_{c}\n" for c in CALLS)
    asm = ".syntax unified\n.thumb\n.text\n"
    for i, c in enumerate(CALLS):
        asm += (f".global waited_{c}\n.type waited_{c}, %function\n.thumb_func\nwaited_{c}:\n push {{r0-r3, r12, lr}}\n vpush {{d0-d7}}\n"
                f" movs r0, #{i}\n bl vita_sound_join_for\n vpop {{d0-d7}}\n pop {{r0-r3, r12, lr}}\n b.w {c}\n")
    asm += ".section .rodata\n.global vita_sound_call_names\nvita_sound_call_names:\n" + "".join(f' .asciz "{c[3:]}"\n' for c in CALLS)
    for name, text in (("sound_calls.h", header), ("sound_calls.s", asm)):
        if not (OUT / name).exists() or (OUT / name).read_text() != text:
            (OUT / name).write_text(text)


def names(files, *flags):
    run = subprocess.run(["/opt/homebrew/opt/llvm/bin/llvm-nm", "-g", *flags, *map(str, files)], capture_output=True, text=True).stdout
    return {line.split()[-1] for line in run.splitlines() if len(line.split()) >= 2}


def check():
    musyx = names((OUT / "obj/musyx").rglob("*.o"), "--defined-only")
    others = [o for d in ("obj/game", "obj/engine", "runtime") for o in (OUT / d).rglob("*.o")]
    stray = sorted(names(others, "-u") & musyx)
    if stray:
        sys.exit("used outside MusyX without waiting for the sound thread: " + " ".join(stray))


if __name__ == "__main__":
    check() if sys.argv[1:] == ["check"] else write()
