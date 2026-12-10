#!/usr/bin/env python3
"""Give the APK a starter shader pipeline cache, so a new install doesn't draw scenes with
objects missing while their pipelines compile (docs/android.md, "The starter shader cache").

    tools/android/pipeline_seed.py write                      # from this Mac's cache
    tools/android/pipeline_seed.py write --from <pipeline_cache.db> --build build/android-arm64-debug
    tools/android/pipeline_seed.py show <db>                  # rows by shader type and version

Aurora skips a draw whose pipeline is still compiling, and a new install has none compiled.
At startup aurora merges `initial_pipeline_cache.db` (read through SDL, so from the APK's
assets on Android) into its own cache and compiles every config in it in the background,
the earliest used first. This copies a desktop cache's configs (the GX state of each
pipeline, not compiled shaders) into the native build's android/assets, which Gradle
packages. Only rows whose config version matches the aurora being built are kept.

The configs come from running the game, so the file stays under build/ and is never
committed; CI's APK has none.
"""
import argparse
import os
import re
import sqlite3
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_SOURCE = Path.home() / "Library/Application Support/Skies Eternal/pipeline_cache.db"
SEED_NAME = "initial_pipeline_cache.db"

# ShaderType values (aurora lib/gfx/pipeline_cache.hpp) and the header naming each config version.
VERSIONS = {
    0: ("extern/aurora/lib/gfx/clear.hpp", "ClearPipelineConfigVersion"),
    1: ("extern/aurora/lib/gx/pipeline.hpp", "GXPipelineConfigVersion"),
}


def current_versions():
    found = {}
    for shader_type, (header, name) in VERSIONS.items():
        text = (ROOT / header).read_text()
        m = re.search(rf"{name}\s*=\s*(\d+)", text)
        if not m:
            sys.exit(f"{header}: no {name} (run git submodule update --init?)")
        found[shader_type] = int(m.group(1))
    return found


def show(db):
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    for row in con.execute("SELECT type, config_version, count(*) FROM pipeline_cache GROUP BY 1, 2"):
        print("type %d, version %d: %d configs" % row)


def write(args):
    source = Path(args.source).expanduser()
    if not source.exists():
        sys.exit(f"{source}: no such cache (run the game once on this machine, or pass --from)")
    assets = Path(args.build).resolve() / "android" / "assets"
    assets.mkdir(parents=True, exist_ok=True)
    out = assets / SEED_NAME
    tmp = out.with_suffix(".tmp")
    if tmp.exists():
        tmp.unlink()

    versions = current_versions()
    # Read through the source's WAL without writing to it (the game may have it open).
    con = sqlite3.connect(f"file:{source}?mode=ro", uri=True)
    con.execute("VACUUM INTO ?", (str(tmp),))
    con.close()

    seed = sqlite3.connect(tmp)
    keep = " OR ".join(f"(type = {t} AND config_version = {v})" for t, v in versions.items())
    dropped = seed.execute(f"DELETE FROM pipeline_cache WHERE NOT ({keep})").rowcount
    kept = seed.execute("SELECT count(*) FROM pipeline_cache").fetchone()[0]
    seed.commit()
    seed.execute("VACUUM")
    seed.close()
    os.replace(tmp, out)
    print(f"{out}: {kept} configs ({dropped} of other versions dropped), {out.stat().st_size // 1024} KB")
    print("Now package it: gradle -p platforms/android assembleDebug -PskiesNativeBuildDir=" + str(Path(args.build).resolve()))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)
    w = sub.add_parser("write", help="copy a desktop cache into the native build's APK assets")
    w.add_argument("--from", dest="source", default=str(DEFAULT_SOURCE), help="pipeline_cache.db to copy")
    w.add_argument("--build", default=str(ROOT / "build/android-arm64-release"), help="native build folder")
    s = sub.add_parser("show", help="count a cache's configs by shader type and version")
    s.add_argument("db")
    args = p.parse_args()
    if args.cmd == "write":
        write(args)
    else:
        show(args.db)


if __name__ == "__main__":
    main()
