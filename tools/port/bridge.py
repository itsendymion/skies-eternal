#!/usr/bin/env python3
"""Generate src/sdk/bridge_generated.c: the game's address-named SDK calls, forwarded to aurora.

Game code calls the SDK by retail address name (`fn_8024DA00` is GXSetArray). For
every such call that aurora or the host C library provides
(docs/inventory/platform_calls.json), this writes a thin wrapper with aurora's
prototype. Calls whose objects differ in size between the GameCube and aurora, or
whose aurora signature differs from the SDK the game was built against, are left
to hand-written adapters (config/bridge.json); until one exists they link to trap
stubs like any other missing function.

Prototypes come from clang's AST of aurora's headers and of the decomp's SDK
reference headers (third_party/dolsdk2004, parsed for PowerPC), so the output
depends only on aurora and the decomp, never on a disc. `check` fails if the
committed file is out of date.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from decomp import DEFAULT_DECOMP, REPO_ROOT

OUTPUT = REPO_ROOT / "src/sdk/bridge_generated.c"
CALLS = REPO_ROOT / "docs/inventory/platform_calls.json"
CONFIG = REPO_ROOT / "config/bridge.json"
AURORA = REPO_ROOT / "extern/aurora"
FORWARDED = ("implemented", "stub", "host libc")
HOST_HEADERS = ("dolphin/dolphin.h", "string.h", "stdlib.h", "stdio.h", "math.h", "stdarg.h")
SDK_HEADERS = ("dolphin.h", "dolphin/gx.h", "dolphin/dvd.h", "dolphin/pad.h", "dolphin/vi.h", "dolphin/ar.h",
               "dolphin/arq.h", "dolphin/card.h", "dolphin/mtx.h")
# Integer types wider than the GameCube's 32 bits on some host. The game passes 32-bit
# values, so the wrapper takes 32-bit values and lets C widen them.
NARROW = {"size_t": "u32", "unsigned long": "u32", "long": "s32", "uintptr_t": "u32", "intptr_t": "s32"}
# 8- and 16-bit integer parameters. A PowerPC callee narrowed these itself, so the game
# may pass any 32-bit value; the wrapper takes an int and narrows it, as the SDK did,
# before passing it to aurora, which trusts its caller to have done it (decision 0013).
NARROW_INTEGERS = {"char", "signed char", "unsigned char", "short", "unsigned short", "_Bool", "bool"}
VARIADIC_FORMS = {"sprintf": ("vsprintf", 2), "printf": ("vprintf", 1)}
# GX calls that write a primitive's vertex data. Any other GX call ends the open
# primitive first (src/sdk/gx_draw.c explains why the game never calls GXEnd).
VERTEX_CALLS = re.compile(r"^GX(Position|Normal|Color|TexCoord|MatrixIndex|Cmd|Param)\w*$")


def unrestrict(qual: str) -> str:
    """Drop `restrict`, which macOS's libc headers spell out and glibc's hide, so the
    output doesn't depend on the host that generated it."""
    return re.sub(r"\s*\b(?:__)?restrict\b", "", qual)


def clang_functions(source: str, args: list[str], clang: str) -> dict[str, dict]:
    """FunctionDecls in a translation unit: name -> {return, params, variadic}."""
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "probe.c"
        path.write_text(source, encoding="utf-8")
        result = subprocess.run([clang, "-fsyntax-only", "-w", "-Xclang", "-ast-dump=json", *args, str(path)],
                                capture_output=True, text=True)
    if not result.stdout:
        raise SystemExit(f"clang failed:\n{result.stderr[:4000]}")
    functions = {}
    for node in json.loads(result.stdout).get("inner", []):
        if node.get("kind") != "FunctionDecl" or node["name"] in functions:
            continue
        qual = unrestrict(node["type"]["qualType"])
        parameters = [p for p in node.get("inner", []) if p.get("kind") == "ParmVarDecl"]
        params = [unrestrict(p["type"]["qualType"]) for p in parameters]
        functions[node["name"]] = {
            "return": qual.split("(", 1)[0].strip(),
            "params": params,
            "narrow": [p["type"].get("desugaredQualType", p["type"]["qualType"]).replace("const ", "").strip()
                       in NARROW_INTEGERS for p in parameters],
            # A bool parameter: converting an int to bool tests all 32 bits, so the wrapper
            # narrows to the byte the SDK's GXBool (u8) kept first.
            "boolean": [p["type"].get("desugaredQualType", p["type"]["qualType"]).replace("const ", "").strip()
                        in ("_Bool", "bool") for p in parameters],
            "variadic": qual.rstrip().endswith("...)"),
        }
    return functions


def host_prototypes(clang: str) -> dict[str, dict]:
    source = "".join(f"#include <{header}>\n" for header in HOST_HEADERS)
    return clang_functions(source, ["-DTARGET_PC", "-I", str(AURORA / "include")], clang)


def sdk_prototypes(decomp: Path, clang: str) -> dict[str, dict]:
    include = decomp / "third_party/dolsdk2004/include"
    source = "".join(f"#include <{header}>\n" for header in SDK_HEADERS)
    return clang_functions(source, ["--target=powerpc-unknown-eabi", "-fdeclspec", "-I", str(include),
                                    "-I", str(include / "libc")], clang)


def narrow(qual: str) -> str:
    return NARROW.get(qual, qual)


def declarator(qual: str, name: str) -> str:
    """Declare `name` with type `qual`, including function-pointer and array types."""
    if "(*)" in qual:
        return qual.replace("(*)", f"(*{name})", 1)
    if qual.endswith("]"):
        base, dims = qual.split("[", 1)
        return f"{base.strip()} {name}[{dims}"
    return f"{qual} {name}"


def plan(calls: list[dict], host: dict, sdk: dict, config: dict) -> tuple[list[dict], list[dict]]:
    adapted = set(config["adapted_types"])
    curated = config["adapters"]
    wrappers, adapters = [], []
    for call in calls:
        symbol, name = call["symbol"], call["sdk_name"]
        if call["aurora"] not in FORWARDED or not name or symbol == name or call["address"] is None:
            continue
        target = call.get("aurora_symbol") or name
        proto = host.get(target) or host.get(name)
        entry = {"symbol": symbol, "name": name, "target": target}
        if name in curated:
            adapters.append({**entry, "reason": curated[name]})
            continue
        if proto is None:
            adapters.append({**entry, "reason": f"no prototype for {target} in aurora's headers"})
            continue
        types = [proto["return"], *proto["params"]]
        hit = sorted({t for t in adapted for q in types if re.search(rf"\b{t}\b", q)})
        if hit:
            adapters.append({**entry, "reason": f"takes {', '.join(hit)}, whose size differs from the GameCube's"})
            continue
        reference = sdk.get(name)
        if reference and len(reference["params"]) != len(proto["params"]) and not proto["variadic"]:
            adapters.append({**entry, "reason": f"aurora takes {len(proto['params'])} parameters, the SDK "
                                                f"{len(reference['params'])}"})
            continue
        if proto["variadic"] and name not in VARIADIC_FORMS:
            adapters.append({**entry, "reason": "variadic"})
            continue
        wrappers.append({**entry, **proto})
    return wrappers, adapters


def render(wrappers: list[dict], adapters: list[dict]) -> str:
    lines = [
        "/*",
        " * Generated by tools/port/bridge.py from docs/inventory/platform_calls.json, aurora's",
        " * headers and config/bridge.json. Do not edit; run `python3 tools/port/bridge.py generate`.",
        " *",
        " * Each function forwards a retail address name the game calls to aurora or the host",
        " * C library. Calls that need a hand-written adapter (src/sdk/) instead:",
        " *",
    ]
    for entry in adapters:
        lines.append(f" *   {entry['symbol']} {entry['name']}: {entry['reason']}")
    lines += [" */", "", '#include "bridge.h"', ""]
    for entry in wrappers:
        params = [narrow(q) for q in entry["params"]]
        names = [f"a{i}" for i in range(len(params))]
        returns = narrow(entry["return"])
        lead = "" if returns == "void" else "return "
        if entry["variadic"]:
            vform, fixed = VARIADIC_FORMS[entry["name"]]
            decl = ", ".join([declarator(q, n) for q, n in zip(params, names)] + ["..."])
            lines += [f"/* {entry['name']} */",
                      f"{returns} {entry['symbol']}({decl}) {{",
                      "    va_list args;",
                      f"    va_start(args, {names[fixed - 1]});",
                      f"    {returns} result = {vform}({', '.join(names[:fixed])}, args);",
                      "    va_end(args);",
                      "    return result;",
                      "}", ""]
            continue
        widened = entry.get("narrow") or [False] * len(params)
        decl = ", ".join(declarator("int" if wide else q, n) for q, n, wide in zip(params, names, widened)) or "void"
        boolean = entry.get("boolean") or [False] * len(params)
        arguments = [(f"({q})(u8){n}" if flag else f"({q}){n}") if wide else n
                     for q, n, wide, flag in zip(params, names, widened, boolean)]
        close = (["    GXEnd();"] if entry["name"].startswith("GX") and not VERTEX_CALLS.match(entry["name"])
                 else [])
        lines += [f"/* {entry['name']} */",
                  f"{returns} {entry['symbol']}({decl}) {{",
                  *close,
                  f"    {lead}{entry['target']}({', '.join(arguments)});",
                  "}", ""]
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("command", choices=("generate", "check"))
    parser.add_argument("--decomp", type=Path, default=DEFAULT_DECOMP)
    parser.add_argument("--clang", default=os.environ.get("CLANG", "clang"))
    args = parser.parse_args()

    calls = json.loads(CALLS.read_text(encoding="utf-8"))["calls"]
    config = json.loads(CONFIG.read_text(encoding="utf-8"))
    wrappers, adapters = plan(calls, host_prototypes(args.clang), sdk_prototypes(args.decomp.resolve(), args.clang),
                              config)
    text = render(wrappers, adapters)
    if args.command == "check":
        if not OUTPUT.exists() or OUTPUT.read_text(encoding="utf-8") != text:
            print("error: src/sdk/bridge_generated.c is out of date; run tools/port/bridge.py generate",
                  file=sys.stderr)
            return 1
        return 0
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(text, encoding="utf-8")
    print(f"bridge: {len(wrappers)} wrappers, {len(adapters)} calls left to adapters")
    return 0


if __name__ == "__main__":
    sys.exit(main())
