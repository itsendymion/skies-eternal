#!/usr/bin/env python3
"""Survey every model file under an extracted disc folder: what the files hold, so the
exporter covers it. Prints counts only (no disc data)."""

import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ninja  # noqa: E402

import multiprocessing

root = None
only = None


def survey(path):
    c = collections.Counter()
    examples = {}

    def note(key, where):
        c[key] += 1
        examples.setdefault(key, where)

    rel = os.path.relpath(path, root)
    if True:
        with open(path, "rb") as fh:
            raw = fh.read()
        try:
            members = ninja.model_files(rel, raw)
        except Exception as e:
            note(f"archive error {type(e).__name__}", rel)
            return c, examples
        for label, data in members:
            where = f"{rel}:{label}"
            note("model file", where)
            try:
                m = ninja.ModelFile(data, where)
            except Exception as e:
                note(f"file error {e}"[:80], where)
                continue
            for t in m.textures:
                note(f"tex fmt {t.format} flags {t.flags}", where)
            for rec in m.records:
                note("record", where)
                for mr in rec.models:
                    if mr is None:
                        continue
                    note(f"modelref flags {mr.flags:#x}", where)
                    if mr.model is None:
                        continue
                    if mr.textures is None:
                        note("modelref without NJTL", where)
                    for node in mr.model.nodes:
                        note(f"node flags {node.flags & 0xFFFF:#x}", where)
                    seen_types = set()
                    for model in mr.model.models.values():
                        for vc in model.vertex_chunks:
                            seen_types.add(vc.type)
                            note(f"vtype {vc.type:#x} flags {vc.flags:#x}", where)
                            if vc.type == 0x2A:
                                for _, _, w in vc.records[:4]:
                                    note(f"0x2A word low byte {w & 0xFF:#x}", where)
                        if model.polygons:
                            for op in model.polygons:
                                if op.kind == "strip":
                                    note(f"strip op {op.op:#x} flags {op.word >> 8:#x} extra {op.header >> 14}", where)
                                elif op.kind == "texture":
                                    note(f"texture op {op.word & 0xFF:#x} flags {op.word >> 8:#x} idhi {op.unit >> 13}"
                                         f" follow {op.following is not None}", where)
                                elif op.kind == "material":
                                    note(f"material op {op.word & 0xFF:#x} blend {(op.word >> 11) & 7}/{(op.word >> 8) & 7}", where)
                                else:
                                    note(f"poly {op.kind} {op.word:#x}", where)
                    note(f"tree vtypes {sorted(seen_types)}", where)
                for mo in rec.motions:
                    if mo is None:
                        continue
                    if isinstance(mo, ninja.Motion):
                        note(f"motion type {mo.type:#x} interp {mo.interpolation:#x}", where)
                    elif isinstance(mo, ninja.CameraMotion):
                        note(f"camera channels {mo.channels:#x} flags {mo.flags:#x} slots {sorted(mo.tracks)}", where)
                    elif isinstance(mo, ninja.ShapeMotion):
                        note(f"shape motion {mo.type:#x}", where)
                    else:
                        note(f"other chunk {mo!r}", where)
                for col in rec.collision:
                    note(f"collision {col!r}", where)

    return c, examples


def main():
    global root, only
    root = sys.argv[1]
    only = sys.argv[2] if len(sys.argv) > 2 else None
    paths = []
    for dirpath, _, files in os.walk(root):
        for f in sorted(files):
            if f.lower().endswith((".mld", ".mlk", ".sml", ".mll")):
                p = os.path.join(dirpath, f)
                if not only or only in p:
                    paths.append(p)
    c = collections.Counter()
    examples = {}
    with multiprocessing.Pool(initializer=_set_root, initargs=(root,)) as pool:
        for fc, fe in pool.imap_unordered(survey, paths, chunksize=8):
            c.update(fc)
            for k, v in fe.items():
                examples.setdefault(k, v)
    for key, n in sorted(c.items()):
        print(f"{n:8d}  {key}   e.g. {examples[key]}")


def _set_root(value):
    global root
    root = value


if __name__ == "__main__":
    main()
