"""Compare two model files the way the game would draw them: the triangles each model
reference draws at rest (model-space corners, texture coordinates, texture names and
wrap, vertex colours, material colour, blend and strip flags), every node's matrix at
every frame of every motion, and every texture's pixels. Used to show that
export then import gives back what the disc holds."""

import numpy as np

import gltf_export
import gltf_import
import gx_texture
import ninja


def _names(record, ref):
    if ref.textures is not None:
        return ref.textures.names
    if record.textures is not None:
        return record.textures.names
    return []


def canonical_triangles(record, ref):
    """The triangles in the order the exporter groups them (per drawing node for a
    rigid tree, then by material), each as (attributes, corners)."""
    triangles, world, rigid = gltf_export.draw_tree(ref.model)
    names = _names(record, ref)
    order = {}
    groups = {}
    for tri in triangles:
        group = (tri.node if rigid else 0, tri.key)
        order.setdefault(group, len(order))
        groups.setdefault(group, []).append(tri)
    out = []
    attributes_of = {}
    for group in groups:
        k = dict(group[1])
        tex = None
        if k["uv"] and k["texture"] is not None:
            tex = names[k["texture"]].lower() if k["texture"] < len(names) else f"#{k['texture']}"
        attributes_of[group] = (tex, gltf_import.sampler_bits(k["texture_word"] or 0) if tex else None, k["uv"],
                                k["colour"], k["normal"], k["strip_flags"], k["blend"],
                                None if k["colour"] else (k["diffuse"] or (255, 255, 255, 255)))
    # Groups in drawing order within a node, but groups that look the same to the
    # comparison kept together (the importer writes each material once).
    for group in sorted(groups, key=lambda g: (g[0], repr(attributes_of[g]), order[g])):
        for tri in groups[group]:
            k = dict(tri.key)
            attributes = attributes_of[group]
            corners = []
            for v, uv in tri.corners:
                corners.append((np.asarray(v.pos, float), uv, v.word if k["colour"] else None))
            out.append((attributes, corners))
    return out


def _motion_world(model, motion, frame):
    samples = gltf_export.sample_motion(model, motion, frame)
    world = []
    for i, node in enumerate(model.nodes):
        parent = world[node.parent] if node.parent is not None else np.identity(4)
        world.append(parent @ gltf_export.trs_matrix(*samples[i]))
    return world


def _shape_difference(model, a, b, tolerance):
    """Where shape motion b morphs a tree's vertices otherwise than a, frame by frame
    (None when it doesn't, or when a does not fit the tree)."""
    records = gltf_export.shape_records(model, a)
    if not records:
        return None
    if not isinstance(b, ninja.ShapeMotion):
        return "not a shape motion after"
    if a.frames != b.frames:
        return f"{a.frames} frames against {b.frames}"
    if gltf_export.shape_records(model, b) != records:
        return "fits the tree otherwise after"
    for rec, i in records:
        positions, normals = gltf_export.vertex_counts(model.nodes[i].model)
        for name, track in a.nodes[rec].items():
            other = b.nodes[rec].get(name)
            if not track:
                continue
            if not other:
                return f"node {i} {name}: no keys after"
            count = positions if name == "pos" else normals
            if not count:
                continue
            for f in range(max(1, a.frames)):
                va = gltf_export.sample_shape(a, track, float(f), count)
                vb = gltf_export.sample_shape(b, other, float(f), count)
                scale = max(1.0, float(np.abs(va).max()) if va.size else 1.0)
                if np.abs(va - vb).max() > tolerance * scale:
                    return f"node {i} {name} at frame {f}"
    return None


def _camera_difference(a, b, tolerance):
    """Where camera motion b shows another eye or target than a, frame by frame (None when
    it doesn't)."""
    if not isinstance(b, ninja.CameraMotion):
        return "not a camera after"
    if a.frames != b.frames:
        return f"{a.frames} frames against {b.frames}"
    if not (a.tracks.get(0) and a.tracks.get(6)):
        return None
    if not (b.tracks.get(0) and b.tracks.get(6)):
        return "no eye or target after"
    for c in (7, 8):
        if a.tracks.get(c) != b.tracks.get(c):
            return f"channel {c} keys differ"
    for f in range(max(1, a.frames)):
        ea, ta = gltf_export.camera_at(a, f)
        eb, tb = gltf_export.camera_at(b, f)
        scale = max(1.0, float(np.abs(ea).max()), float(np.abs(ta).max()))
        if np.abs(np.subtract(ea, eb)).max() > tolerance * scale:
            return f"eye at frame {f}: {list(ea)} against {list(eb)}"
        if np.abs(np.subtract(ta, tb)).max() > tolerance * scale:
            return f"target at frame {f}: {list(ta)} against {list(tb)}"
    return None


def _decode(t):
    if t.format not in gx_texture.BLOCKS:
        return None
    palette = None
    if t.format in (8, 9) and t.flags & 0x08:
        palette = t.image[t.texels - (32 if t.format == 8 else 512):t.texels]
    return gx_texture.decode(t.format, t.width, t.height, t.image[t.texels:], palette, (t.flags >> 4) & 3)


def compare(a_bytes, b_bytes, label="", position_tolerance=2e-3, uv_tolerance=1.5 / 1024, limit=10):
    """Differences between two model files as the game would show them (a list of
    strings, empty when they draw the same)."""
    a = ninja.ModelFile(a_bytes, label)
    b = ninja.ModelFile(b_bytes, label)
    out = []

    def note(text):
        if len(out) < limit:
            out.append(text)

    if len(a.records) != len(b.records):
        note(f"{len(a.records)} records against {len(b.records)}")
        return out
    for ri, (ra, rb) in enumerate(zip(a.records, b.records)):
        for k, (ma, mb) in enumerate(zip(ra.models, rb.models)):
            if (ma is None or ma.model is None) != (mb is None or mb.model is None):
                note(f"{ra.name} model {k}: present in one only")
                continue
            if ma is None or ma.model is None:
                continue
            ta = canonical_triangles(ra, ma)
            tb = canonical_triangles(rb, mb)
            if len(ta) != len(tb):
                note(f"{ra.name} model {k}: {len(ta)} triangles against {len(tb)}")
                continue
            scale = max(1.0, max((float(np.abs(c[0]).max()) for _, cs in ta for c in cs), default=1.0))
            for n, ((xa, ca), (xb, cb)) in enumerate(zip(ta, tb)):
                if xa != xb:
                    note(f"{ra.name} model {k} triangle {n}: {xa} against {xb}")
                    break
                bad = None
                for (pa, ua, wa), (pb, ub, wb) in zip(ca, cb):
                    if np.abs(pa - pb).max() > position_tolerance * scale:
                        bad = f"corner {pa.tolist()} against {pb.tolist()}"
                    elif (ua is None) != (ub is None) or (ua and max(abs(ua[0] - ub[0]), abs(ua[1] - ub[1])) > uv_tolerance):
                        bad = f"texture coordinates {ua} against {ub}"
                    elif wa != wb:
                        bad = f"colour {wa} against {wb}"
                if bad:
                    note(f"{ra.name} model {k} triangle {n}: {bad}")
                    break
        # Motions, through every model reference they move.
        for mi, (oa, ob) in enumerate(zip(ra.motions, rb.motions)):
            if isinstance(oa, ninja.ShapeMotion):
                for k, ma in enumerate(ra.models):
                    if ma is None or ma.model is None:
                        continue
                    bad = _shape_difference(ma.model, oa, ob, position_tolerance)
                    if bad:
                        note(f"{ra.name} shape {mi} model {k}: {bad}")
                continue
            if isinstance(oa, ninja.CameraMotion):
                bad = _camera_difference(oa, ob, position_tolerance)
                if bad:
                    note(f"{ra.name} camera {mi}: {bad}")
                continue
            if not isinstance(oa, ninja.Motion):
                continue
            if not isinstance(ob, ninja.Motion):
                note(f"{ra.name} motion {mi}: not a motion after")
                continue
            if oa.frames != ob.frames:
                note(f"{ra.name} motion {mi}: {oa.frames} frames against {ob.frames}")
                continue
            for k, (ma, mb) in enumerate(zip(ra.models, rb.models)):
                if ma is None or ma.model is None or mb is None or mb.model is None:
                    continue
                if len(gltf_export.motion_nodes(ma.model)) != len(oa.nodes):
                    continue
                scale = 1.0
                bad = None
                for f in range(max(1, oa.frames)):
                    wa = _motion_world(ma.model, oa, float(f))
                    wb = _motion_world(mb.model, ob, float(f))
                    for i, (x, y) in enumerate(zip(wa, wb)):
                        scale = max(scale, float(np.abs(x[:3, 3]).max()))
                        if (np.abs(x[:3, 3] - y[:3, 3]).max() > position_tolerance * scale
                                or np.abs(x[:3, :3] - y[:3, :3]).max()
                                > 5e-3 * max(1.0, float(np.abs(x[:3, :3]).max()))):
                            bad = f"node {i} at frame {f}"
                            break
                    if bad:
                        break
                if bad:
                    note(f"{ra.name} motion {mi} model {k}: {bad} moves differently")
    # Textures.
    tb = b.texture_by_name()
    same_order = [t.name.lower() for t in a.textures] == [t.name.lower() for t in b.textures[:len(a.textures)]]
    for n, t in enumerate(a.textures):
        # Names repeat in some archives (with other pixels), so pair by place when the
        # list is kept.
        u = b.textures[n] if same_order else tb.get(t.name.lower())
        if u is None:
            note(f"texture {t.name} missing")
            continue
        if t.image == u.image:
            continue
        pa, pb = _decode(t), _decode(u)
        if pa is None or pb is None or pa.shape != pb.shape or not np.array_equal(pa, pb):
            note(f"texture {t.name} pixels differ")
    return out
