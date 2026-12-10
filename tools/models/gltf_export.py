"""Draw a model file the way the game's drawers do, and write what they draw as glTF 2.0.

The game draws a Ninja object tree by walking it depth first with a matrix stack
(chunk_cpu_walk_tree_without_motion, motion_walk_tree): each node's model transforms its
vertex chunks into a shared vertex buffer (chunk_cpu_transform_vertices_plain), then
draws its strip chunks from that buffer (chunk_cpu_walk_strips_plain), with the
texture, material and blend state its texture, material and blend chunks set. Weighted
vertex chunks (0x2C) write or add a share of a vertex from each node, which is how the
characters bend; a strip list cached by one model (op 4) is drawn by a later one (op 5),
after the later nodes have written their shares.

This module runs that walk at the model's rest pose, records each triangle the strips
draw with the vertex buffer as it stands at that moment, and writes:

  - a tree with no weighted or shared vertices as one mesh per node, in the node's own
    space (the hierarchy stays editable);
  - any other tree as one skinned mesh whose joints are the tree's nodes;
  - each motion (NMDM) whose node count fits the tree as an animation, sampled at every
    frame as the game samples it (linear or spline vectors, angles by their shortest
    16-bit difference, quaternions);
  - each camera motion (NCAM) as an animated camera, the eye interpolated and the
    target stepped as motion_sample_camera does;
  - the records of a model file as nodes placed at their position, rotation and scale;
  - the textures, decoded from the file's GVR archive, as PNG images.

Everything the glTF format has no place for (strip flags, texture flags, blend factors,
record ids and keys, node flags) is kept in `extras`, named after the field it comes
from, so a reader of the glTF can write the model back.
"""

import io
import json
import math
import struct
from collections import OrderedDict

import numpy as np

import gx_texture
import ninja

FPS = 30.0             # the field and battle logic run at 30 frames a second (fn_801DC420)
ANGLE = 2 * math.pi / 65536.0   # lbl_8034D204: a Ninja angle unit in radians

# GX blend factors (material chunks' bits 11-13 and 8-10, lbl_802DAD78 maps them 1:1).
# Factor 2 and 3 are the other side's colour: the destination's in the source slot, the
# source's in the destination slot. Extras name each slot's factors with these; BLEND is
# the destination slot's names, which exports before 2026-11-18 used for both slots
# (gltf_import reads either).
BLEND_SRC = ["zero", "one", "dst_colour", "inv_dst_colour", "src_alpha", "inv_src_alpha",
             "dst_alpha", "inv_dst_alpha"]
BLEND = ["zero", "one", "src_colour", "inv_src_colour", "src_alpha", "inv_src_alpha",
         "dst_alpha", "inv_dst_alpha"]

# --- matrices (column vectors, as GX and the game's matrix stack) ---------------------------


def m_translate(v):
    m = np.identity(4)
    m[:3, 3] = v
    return m


def m_scale(v):
    return np.diag([v[0], v[1], v[2], 1.0])


def m_rot(axis, angle):
    c, s = math.cos(angle), math.sin(angle)
    m = np.identity(4)
    i, j = {"x": (1, 2), "y": (2, 0), "z": (0, 1)}[axis]
    m[i, i] = c
    m[j, j] = c
    m[i, j] = -s
    m[j, i] = s
    return m


def m_euler(angles, other_order):
    """render_matrix_current_rotate_euler: Z, Y, X applied to the current matrix in that
    order (so a point is turned about X first); node flag 0x20 turns about Z last."""
    x, y, z = (a * ANGLE for a in angles)
    if other_order:
        return m_rot("y", y) @ m_rot("x", x) @ m_rot("z", z)
    return m_rot("z", z) @ m_rot("y", y) @ m_rot("x", x)


def m_quat(q):
    x, y, z, w = q
    n = math.sqrt(x * x + y * y + z * z + w * w) or 1.0
    x, y, z, w = x / n, y / n, z / n, w / n
    m = np.identity(4)
    m[:3, :3] = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                 [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                 [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    return m


def quat_of(m):
    """Unit quaternion (x, y, z, w) of a rotation matrix's 3x3 part."""
    a = m[:3, :3]
    t = a[0, 0] + a[1, 1] + a[2, 2]
    if t > 0:
        s = math.sqrt(t + 1.0) * 2
        q = ((a[2, 1] - a[1, 2]) / s, (a[0, 2] - a[2, 0]) / s, (a[1, 0] - a[0, 1]) / s, 0.25 * s)
    elif a[0, 0] > a[1, 1] and a[0, 0] > a[2, 2]:
        s = math.sqrt(1.0 + a[0, 0] - a[1, 1] - a[2, 2]) * 2
        q = (0.25 * s, (a[0, 1] + a[1, 0]) / s, (a[0, 2] + a[2, 0]) / s, (a[2, 1] - a[1, 2]) / s)
    elif a[1, 1] > a[2, 2]:
        s = math.sqrt(1.0 + a[1, 1] - a[0, 0] - a[2, 2]) * 2
        q = ((a[0, 1] + a[1, 0]) / s, 0.25 * s, (a[1, 2] + a[2, 1]) / s, (a[0, 2] - a[2, 0]) / s)
    else:
        s = math.sqrt(1.0 + a[2, 2] - a[0, 0] - a[1, 1]) * 2
        q = ((a[0, 2] + a[2, 0]) / s, (a[1, 2] + a[2, 1]) / s, 0.25 * s, (a[1, 0] - a[0, 1]) / s)
    n = math.sqrt(sum(c * c for c in q))
    return [c / n for c in q]


def euler_quat(angles, other_order):
    return quat_of(m_euler(angles, other_order))


def node_rest(node):
    """(translation, rotation quaternion, scale) of a node at rest, as
    chunk_cpu_walk_tree_without_motion applies it (flags 1, 2, 4 leave out the
    position, rotation or scale)."""
    f = node.flags
    t = [0.0, 0.0, 0.0] if f & 1 else list(node.pos)
    if f & 2:
        r = [0.0, 0.0, 0.0, 1.0]
    elif f & 0x400:
        r = quat_of(m_quat(list(node.quat) + [node.quat_w]))
    else:
        r = euler_quat(node.angles, f & 0x20)
    s = [1.0, 1.0, 1.0] if f & 4 else list(node.scale)
    return t, r, s


def trs_matrix(t, r, s):
    return m_translate(t) @ m_quat(r) @ m_scale(s)


# --- motions ---------------------------------------------------------------------------------


def _bracket(track, frame):
    """motion_find_keys_32bit: the last key at or before the frame, the next one (the
    first after the last), and the fraction between them."""
    lo, hi = 0, len(track)
    while hi - lo > 1:
        mid = (lo + hi) >> 1
        if frame >= track[mid][0]:
            lo = mid
        else:
            hi = mid
    a = track[lo]
    b = track[lo + 1] if lo < len(track) - 1 else track[0]
    span = b[0] - a[0]
    t = (frame - a[0]) / span if span > 0 else frame - a[0]
    return a, b, t, lo


def sample_vector(track, frame, spline):
    if not spline or len(track) < 2:
        a, b, t, _ = _bracket(track, frame)
        return [a[1][i] + t * (b[1][i] - a[1][i]) for i in range(3)]
    # motion_f32_vector_spline_at: cyclic Catmull-Rom through four keys.
    n = len(track)
    _, _, _, i = _bracket(track, frame)
    p, c, nx, fo = track[(i + n - 1) % n], track[i], track[(i + 1) % n], track[(i + 2) % n]
    d = nx[0] - c[0]
    t = (frame - c[0]) / (d if d > 0 else 1.0)
    t2, t3 = t * t, t * t * t
    w = (0.5 * ((-t3 + 2 * t2) - t), 1.0 + (1.5 * t3 - 2.5 * t2), 0.5 * t + (-1.5 * t3 + 2 * t2),
         0.5 * (t3 - t2))
    return [w[0] * p[1][k] + w[1] * c[1][k] + w[2] * nx[1][k] + w[3] * fo[1][k] for k in range(3)]


def _s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def sample_angles(track, frame):
    """motion_s32_angles_at with the default wrapped blend: each axis moves by the 16-bit
    difference of the two keys, the shortest way round."""
    a, b, t, _ = _bracket(track, frame)
    return [int(a[1][i] + t * _s16(b[1][i] - a[1][i])) for i in range(3)]


def sample_quat(track, frame):
    a, b, t, _ = _bracket(track, frame)
    q = [a[1][i] + t * (b[1][i] - a[1][i]) for i in range(4)]
    n = math.sqrt(sum(c * c for c in q)) or 1.0
    return [c / n for c in q]


def motion_nodes(model):
    """Tree nodes that take a node record of a motion: all but flag 0x40
    (motion_resolve_node steps the record only without it)."""
    return [i for i, n in enumerate(model.nodes) if not n.flags & 0x40]


def sample_motion(model, motion, frame):
    """Each node's (t, r, s) at a frame, as motion_resolve_node and motion_apply_node give
    them; nodes the motion has no channel for keep their own values."""
    out = []
    users = motion_nodes(model)
    record_of = {node: k for k, node in enumerate(users)}
    for i, node in enumerate(model.nodes):
        t, r, s = list(node.pos), None, list(node.scale)
        k = record_of.get(i)
        data = motion.nodes[k] if k is not None and k < len(motion.nodes) else {}
        if "pos" in data:
            t = sample_vector(data["pos"], frame, motion.spline)
        if "ang" in data:
            r = euler_quat(sample_angles(data["ang"], frame), node.flags & 0x20)
        elif "quat" in data:
            r = quat_of(m_quat(sample_quat(data["quat"], frame)))
        if r is None:
            if node.flags & 0x400:
                r = quat_of(m_quat(list(node.quat) + [node.quat_w]))
            else:
                r = euler_quat(node.angles, node.flags & 0x20)
        if "scale" in data:
            s = sample_vector(data["scale"], frame, motion.spline)
        out.append((t, r, s))
    return out


# --- drawing a tree --------------------------------------------------------------------------


class Vtx:
    """A vertex buffer slot as drawn. src: the vertex records it came from, as (node,
    position index, normal index or None, weight); the indices count through the node's
    vertex list as a shape motion's value arrays do."""
    __slots__ = ("pos", "nrm", "word", "joints", "node", "local", "local_nrm", "weighted", "src")

    def __init__(self, pos, nrm, word, joints, node, local, local_nrm, weighted, src=()):
        self.pos, self.nrm, self.word = pos, nrm, word
        self.joints, self.node = joints, node
        self.local, self.local_nrm, self.weighted = local, local_nrm, weighted
        self.src = src


class State:
    """The render state the polygon chunks set and later chunks inherit."""

    def __init__(self):
        self.texture = None        # (texture id, texture chunk word, unit)
        self.diffuse = None        # material chunk colours as RGBA bytes
        self.ambient = None
        self.specular = None
        self.blend = (4, 5)        # src, dst (GX factors)
        self.material_word = None
        self.material_raw = None   # (word, values) of the last material chunk
        self.texture_raw = None    # (word, unit, following units) of the last texture chunk


class Triangle:
    __slots__ = ("key", "corners", "node")

    def __init__(self, key, corners, node):
        self.key, self.corners, self.node = key, corners, node


def material_colours(word, values):
    """material_apply_material_chunk: the colours a material chunk holds, by bit of
    (op - 0x10): 1 diffuse, 2 ambient, 4 specular, each two units whose bytes give
    (r, g, b, a) = (b2, b1, b0, b3)."""
    out = {}
    k = 0
    bits = (word & 0xFF) - 0x10
    for bit, name in ((1, "diffuse"), (2, "ambient"), (4, "specular")):
        if bits & bit:
            if k + 1 >= len(values):
                break
            first, second = values[k], values[k + 1]
            k += 2
            out[name] = (second >> 8, first & 0xFF, first >> 8, second & 0xFF)
    return out


def draw_tree(model, morph=None):
    """Walk a NinjaModel at rest as the game draws it. Returns (triangles, matrices,
    rigid): each triangle with its material key and three Vtx; the model-space matrix
    of each node; whether every drawn vertex belongs, unweighted, to the node that draws
    it. morph: {node: (positions, normals)} draws those nodes' vertex records with
    these values (either may be None), as shape_morph_between_keys writes them: one
    position per record of the vertex list, one normal per record of a chunk with
    normals."""
    nodes = model.nodes
    world = [None] * len(nodes)
    for i, node in enumerate(nodes):
        parent = world[node.parent] if node.parent is not None else np.identity(4)
        world[i] = parent @ trs_matrix(*node_rest(node))
    buffer = {}
    caches = {}
    state = State()
    kind = [0x29]
    triangles = []
    rigid = [True]

    cursors = {}

    def records(i, chunk):
        positions, normals = morph.get(i, (None, None)) if morph else (None, None)
        p_at, n_at = cursors.get(i, (0, 0))
        out = []
        for pos, nrm, word in chunk.records:
            if positions is not None:
                pos = [float(c) for c in positions[p_at]]
            n_index = None
            if nrm is not None:
                if normals is not None:
                    nrm = [float(c) for c in normals[n_at]]
                n_index = n_at
                n_at += 1
            out.append((pos, nrm, word, (p_at, n_index)))
            p_at += 1
        cursors[i] = (p_at, n_at)
        return out

    def transform(i, chunk):
        m = world[i]
        rot = m[:3, :3]
        for k, (pos, nrm, word, (p_index, n_index)) in enumerate(records(i, chunk)):
            p = m @ np.array([pos[0], pos[1], pos[2], 1.0])
            n = rot @ np.array(nrm) if nrm is not None else None
            if chunk.type == 0x2C:
                index = chunk.index + (word & 0xFFFF)
                w = (word >> 16) * ninja.WEIGHT_SCALE
                if chunk.flags & 0x7F == 0 or index not in buffer:
                    buffer[index] = Vtx(w * p[:3], w * n, None, {i: w}, i, pos, nrm, True,
                                        ((i, p_index, n_index, w),))
                else:
                    old = buffer[index]
                    joints = dict(old.joints)
                    joints[i] = joints.get(i, 0.0) + w
                    buffer[index] = Vtx(old.pos + w * p[:3], old.nrm + w * n, None, joints, i, None, None,
                                        True, old.src + ((i, p_index, n_index, w),))
            else:
                index = chunk.index + k
                buffer[index] = Vtx(p[:3], n, word, {i: 1.0}, i, pos, nrm, False, ((i, p_index, n_index, 1.0),))

    def walk(ops, i):
        for position, op in enumerate(ops):
            if op.kind == "end":
                return
            if op.kind == "blend":
                state.blend = ((op.word >> 11) & 7, (op.word >> 8) & 7)
            elif op.kind == "cache":
                caches[op.slot] = ops[position + 1:]
                return
            elif op.kind == "recall":
                if op.slot in caches:
                    walk(caches[op.slot], i)
            elif op.kind == "texture":
                state.texture = (op.unit & 0x1FFF, op.word, op.unit)
                state.texture_raw = (op.word, op.unit, tuple(op.following) if op.following else None)
            elif op.kind == "material":
                cols = material_colours(op.word, op.values)
                state.diffuse = cols.get("diffuse", state.diffuse)
                state.ambient = cols.get("ambient", state.ambient)
                state.specular = cols.get("specular", state.specular)
                state.blend = ((op.word >> 11) & 7, (op.word >> 8) & 7)
                state.material_word = op.word
                state.material_raw = (op.word, tuple(op.values))
            elif op.kind == "strip" and op.strips is not None:
                strip(op, i)

    def strip(op, i):
        uv = op.op in (0x41, 0x42)
        scale = 256.0 if op.op == 0x41 else 1024.0
        flags = op.word >> 8
        key = (
            ("texture", state.texture[0] if uv and state.texture else None),
            ("texture_word", state.texture[1] if uv and state.texture else None),
            ("uv", uv),
            ("colour", kind[0] in (0x2A, 0x23)),
            ("normal", kind[0] in (0x29, 0x2A, 0x2B)),
            ("diffuse", state.diffuse),
            ("blend", state.blend),
            ("strip_flags", flags),
            ("strip_op", op.op),
            ("material_raw", state.material_raw),
            ("texture_raw", state.texture_raw if uv else None),
        )
        for s in op.strips:
            corners = []
            for index, pair, _ in s.corners:
                v = buffer.get(index)
                if v is None:
                    v = Vtx(np.zeros(3), None, None, {i: 1.0}, i, None, None, False)
                if v.weighted or v.node != i:
                    rigid[0] = False
                texcoord = (pair[0] / scale, pair[1] / scale) if uv else None
                corners.append((v, texcoord))
            for k in range(len(corners) - 2):
                a, b, c = corners[k], corners[k + 1], corners[k + 2]
                # Every other triangle of a strip turns the other way; a negative count
                # starts the strip turned the other way.
                if (k & 1) ^ s.reversed:
                    a, b = b, a
                triangles.append(Triangle(key, (a, b, c), i))

    for i, node in enumerate(nodes):
        if node.model is None or node.flags & 8:
            continue
        m = node.model
        for chunk in m.vertex_chunks:
            transform(i, chunk)
            kind[0] = 0x29 if chunk.type == 0x2C else chunk.type
        if m.polygons:
            walk(m.polygons, i)
    return triangles, world, rigid[0]


# --- shape motions ------------------------------------------------------------------------------


def vertex_counts(chunk_model):
    """(positions, normals) a shape motion's value arrays hold for a model's vertex list."""
    chunks = chunk_model.vertex_chunks if chunk_model is not None else []
    return sum(c.count for c in chunks), sum(c.count for c in chunks if c.stride >= 6)


def shape_records(model, shape):
    """Which tree node each of a shape motion's node records morphs: [(record, node)] for
    the records with tracks whose node draws (shape_walk_tree: every node without flag
    0x80 takes a record in walk order; one without a model, or hidden, steps past it).
    None when the motion does not fit the tree (too few records, or a value array that
    would run past the file for the node's vertex count)."""
    walkers = [i for i, n in enumerate(model.nodes) if not n.flags & 0x80]
    if not isinstance(shape, ninja.ShapeMotion) or not shape.nodes or len(shape.nodes) < len(walkers):
        return None
    out = []
    for rec, i in enumerate(walkers):
        tracks = shape.nodes[rec]
        node = model.nodes[i]
        if not tracks or node.model is None or node.flags & 8 or not node.model.vertex_chunks:
            continue
        positions, normals = vertex_counts(node.model)
        try:
            for name, track in tracks.items():
                count = positions if name == "pos" else normals
                if not count and name == "pos" and track:
                    return None
                for _, at in track:
                    shape.r.check(at, 12 * count)
        except ninja.Malformed:
            return None
        out.append((rec, i))
    return out or None


def sample_shape(shape, track, frame, count):
    """A track's values at a frame (shape_morph_between_keys: the two keys around it,
    blended linearly)."""
    a, b, t, _ = _bracket(track, frame)
    va = shape.values(a[1], count)
    if b[1] == a[1]:
        return va
    return va * (1.0 - t) + shape.values(b[1], count) * t


def shape_weights(shape, records, frame):
    """A shape motion at a frame as morph weights: each track's two keys around it give
    their value arrays weights (1 - t, t). Returns {(record, track name, value array):
    weight}."""
    w = {}
    for rec, _ in records:
        for name, track in shape.nodes[rec].items():
            if not track:
                continue
            a, b, t, _ = _bracket(track, frame)
            w[(rec, name, a[1])] = w.get((rec, name, a[1]), 0.0) + 1.0 - t
            w[(rec, name, b[1])] = w.get((rec, name, b[1]), 0.0) + t
    return w


# --- glTF writer -------------------------------------------------------------------------------


class Gltf:
    def __init__(self):
        self.j = OrderedDict(asset={"version": "2.0", "generator": "skies-eternal tools/models"})
        self.bin = bytearray()
        for k in ("scenes", "nodes", "meshes", "materials", "textures", "images", "samplers",
                  "accessors", "bufferViews", "skins", "animations", "cameras"):
            self.j[k] = []
        self.extensions = set()

    def add(self, kind, obj):
        self.j[kind].append(obj)
        return len(self.j[kind]) - 1

    def view(self, data, target=None):
        while len(self.bin) % 4:
            self.bin.append(0)
        v = {"buffer": 0, "byteOffset": len(self.bin), "byteLength": len(data)}
        if target:
            v["target"] = target
        self.bin += data
        return self.add("bufferViews", v)

    def accessor(self, array, kind, target=None, normalized=False, minmax=False):
        array = np.ascontiguousarray(array)
        ctype = {np.dtype("float32"): 5126, np.dtype("uint16"): 5123, np.dtype("uint32"): 5125,
                 np.dtype("uint8"): 5121}[array.dtype]
        a = {"bufferView": self.view(array.tobytes(), target), "componentType": ctype,
             "count": int(array.shape[0]), "type": kind}
        if normalized:
            a["normalized"] = True
        if minmax:
            flat = array.reshape(array.shape[0], -1)
            a["min"] = [float(x) for x in flat.min(0)]
            a["max"] = [float(x) for x in flat.max(0)]
        return self.add("accessors", a)

    def glb(self):
        j = OrderedDict((k, v) for k, v in self.j.items() if v != [])
        if self.extensions:
            j["extensionsUsed"] = sorted(self.extensions)
        while len(self.bin) % 4:
            self.bin.append(0)
        j["buffers"] = [{"byteLength": len(self.bin)}]
        text = json.dumps(j, separators=(",", ":")).encode()
        while len(text) % 4:
            text += b" "
        out = io.BytesIO()
        out.write(struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(text) + 8 + len(self.bin)))
        out.write(struct.pack("<I4s", len(text), b"JSON"))
        out.write(text)
        out.write(struct.pack("<I4s", len(self.bin), b"BIN\0"))
        out.write(self.bin)
        return out.getvalue()


def png_bytes(rgba):
    from PIL import Image
    out = io.BytesIO()
    Image.fromarray(rgba, "RGBA").save(out, "PNG", optimize=False)
    return out.getvalue()


WRAP = {0: 33071, 1: 10497, 2: 33648}   # GX clamp, repeat, mirror -> GL


class Exporter:
    """Turns one ModelFile into a glTF scene."""

    def __init__(self, mf, label, texture_override=None, fps=FPS, without=()):
        self.mf = mf
        self.without = set(without)
        self.label = label
        self.fps = fps
        self.g = Gltf()
        self.images = {}       # texture name -> image index
        self.materials = {}
        self.textures_by_name = mf.texture_by_name()
        self.texture_override = texture_override
        self.stats = {"triangles": 0, "meshes": 0, "animations": 0, "cameras": 0, "skins": 0,
                      "shape_animations": 0, "missing_textures": set()}
        # mesh index -> (mode, [per primitive: each vertex's records]): which vertex
        # records each exported vertex came from, for writing shape motions back.
        self.vertex_sources = {}
        self.mesh_targets = {}   # mesh index -> its targets' (motion item, record, track, value array, node)

    # textures

    def image(self, name):
        if name in self.images:
            return self.images[name]
        t = self.textures_by_name.get(name.lower())
        if t is None or t.format not in gx_texture.BLOCKS:
            self.images[name] = None
            self.stats["missing_textures"].add(name)
            return None
        rgba = None
        if self.texture_override:
            rgba = self.texture_override(self.label, t)
        if rgba is None:
            palette = None
            if t.format in (8, 9) and t.flags & 0x08:
                start = t.texels - (32 if t.format == 8 else 512)
                palette = t.image[start:t.texels]
            rgba = gx_texture.decode(t.format, t.width, t.height, t.image[t.texels:], palette,
                                     (t.flags >> 4) & 3)
        view = self.g.view(png_bytes(rgba))
        index = self.g.add("images", {"name": t.name, "mimeType": "image/png", "bufferView": view})
        self.images[name] = (index, bool((rgba[..., 3] < 255).any()), t)
        return self.images[name]

    def material(self, key, texture_names):
        k = dict(key)
        cache_key = (key, tuple(texture_names) if texture_names else None)
        if cache_key in self.materials:
            return self.materials[cache_key]
        flags = k["strip_flags"]
        src, dst = k["blend"]
        diffuse = k["diffuse"] or (255, 255, 255, 255)
        tex = None
        name = "untextured"
        if k["uv"] and k["texture"] is not None and texture_names and k["texture"] < len(texture_names):
            name = texture_names[k["texture"]]
            tex = self.image(name)
        pbr = {"metallicFactor": 0.0, "roughnessFactor": 1.0}
        # chunk_gpu_load_material_simple_light1: a textured strip takes white with the
        # diffuse alpha as its material colour (mode 2), an untextured one the diffuse
        # colour (mode 1); vertex colours (0x2A, 0x23) replace it.
        if k["colour"]:
            base = [1.0, 1.0, 1.0, 1.0]
        elif tex:
            base = [1.0, 1.0, 1.0, diffuse[3] / 255.0]
        else:
            base = [c / 255.0 for c in diffuse]
        pbr["baseColorFactor"] = base
        m = {"name": f"{name}", "pbrMetallicRoughness": pbr, "doubleSided": True}
        if tex:
            word = k["texture_word"]
            # material_bind_list_texture: 0x2000 / 0x8000 clamp / mirror S, 0x1000 /
            # 0x4000 the same for T.
            wrap_s = 0 if word & 0x2000 else 2 if word & 0x8000 else 1
            wrap_t = 0 if word & 0x1000 else 2 if word & 0x4000 else 1
            sampler = self.g.add("samplers", {"wrapS": WRAP[wrap_s], "wrapT": WRAP[wrap_t],
                                              "magFilter": 9729, "minFilter": 9987})
            pbr["baseColorTexture"] = {"index": self.g.add("textures", {"sampler": sampler, "source": tex[0]})}
        transparent = bool(flags & 0x08)
        if transparent:
            m["alphaMode"] = "BLEND"
        elif (tex and tex[1]) or base[3] < 1.0:
            m["alphaMode"] = "MASK"
            m["alphaCutoff"] = 0.5
        # GX blend (zero, one) keeps what is behind: the strips draw nothing (the field's
        # man and moonfish records have some). So does an untextured multiply (source
        # times the destination's colour): 1,256 boxes and 146 specks on the disc, inside
        # the potted plants of Pirate Isle (a002a's wall records, node 1, white), the
        # townspeople (man.0, grey 178) and creatures (cr009), none of which the game
        # shows; glTF cannot multiply, and they exported as opaque or dark boxes. Shown
        # as fully clear; extras keep the colour and factors.
        multiply = (src, dst) in ((2, 0), (0, 2))
        draws_nothing = (src, dst) == (0, 1) or (multiply and not k["colour"] and not tex)
        if draws_nothing:
            m["alphaMode"] = "BLEND"
            m.pop("alphaCutoff", None)
            base[3] = 0.0
        unlit = k["colour"] or bool(flags & 0x01) or not k["normal"]
        if unlit:
            m["extensions"] = {"KHR_materials_unlit": {}}
            self.g.extensions.add("KHR_materials_unlit")
        m["extras"] = {
            "strip_flags": flags,
            "blend": [BLEND_SRC[src], BLEND[dst]],
            "additive": dst == 1,
            "texture_word": k["texture_word"],
            "texture_id": k["texture"],
            "diffuse": list(diffuse),
            "strip_op": k["strip_op"],
            "vertex_normals": bool(k["normal"]),
            "draws_nothing": draws_nothing,
            "multiply": multiply,
            # Flat lists of numbers, which survive Blender's custom properties: the
            # material chunk's word and values, the texture chunk's word, unit and any
            # following units.
            "material_chunk": [k["material_raw"][0], *k["material_raw"][1]] if k["material_raw"] else None,
            "texture_chunk": ([k["texture_raw"][0], k["texture_raw"][1], *(k["texture_raw"][2] or ())]
                              if k["texture_raw"] else None),
        }
        index = self.g.add("materials", m)
        self.materials[cache_key] = index
        return index

    # meshes

    def mesh(self, triangles, texture_names, mode, matrices=None, joints_of=None, name="", targets=None,
             target_names=None, target_ids=()):
        """mode "local": positions in the drawing node's space; "model": model space with
        joints. targets: morph targets, each the triangle list draw_tree gave with a
        shape motion's values (aligned with `triangles`). Returns a mesh index, or None
        without triangles."""
        targets = targets or []

        def corner(v):
            if mode == "local":
                pos = tuple(v.local) if v.local is not None else (0.0, 0.0, 0.0)
                nrm = tuple(v.local_nrm) if v.local_nrm is not None else None
            else:
                pos = tuple(float(c) for c in v.pos)
                nrm = None
                if v.nrm is not None:
                    n = np.asarray(v.nrm, float)
                    ln = float(np.linalg.norm(n))
                    nrm = tuple(n / ln) if ln > 0 else (0.0, 1.0, 0.0)
            return pos, nrm

        groups = OrderedDict()
        for n, tri in enumerate(triangles):
            groups.setdefault(tri.key, []).append(n)
        prims = []
        sources = []
        for key, members in groups.items():
            k = dict(key)
            tris = [triangles[n] for n in members]
            verts = OrderedDict()
            srcs = []
            indices = []
            for n in members:
                tri = triangles[n]
                # The strips' winding, as draw_tree turns it, faces the way the normals
                # point (counter-clockwise, as glTF wants).
                for c, (v, uv) in enumerate(tri.corners):
                    pos, nrm = corner(v)
                    joints = tuple(sorted(v.joints.items(), key=lambda kv: -kv[1])[:4]) if mode == "model" else ()
                    morphs = tuple(corner(t[n].corners[c][0]) for t in targets)
                    vk = (pos, nrm, uv, v.word if k["colour"] else None, joints, morphs)
                    if vk not in verts:
                        verts[vk] = len(verts)
                        srcs.append(v.src)
                    indices.append(verts[vk])
            keys = list(verts)
            sources.append(srcs)
            attrs = {}
            pos = np.array([vk[0] for vk in keys], np.float32)
            attrs["POSITION"] = self.g.accessor(pos, "VEC3", 34962, minmax=True)
            if k["normal"] and all(vk[1] is not None for vk in keys):
                nrm = np.array([vk[1] for vk in keys], np.float32)
                lengths = np.linalg.norm(nrm, axis=1, keepdims=True)
                nrm = np.where(lengths > 1e-8, nrm / np.maximum(lengths, 1e-8), [0, 1, 0]).astype(np.float32)
                attrs["NORMAL"] = self.g.accessor(nrm, "VEC3", 34962)
            if k["uv"]:
                attrs["TEXCOORD_0"] = self.g.accessor(np.array([vk[2] for vk in keys], np.float32), "VEC2", 34962)
            if k["colour"]:
                words = [0xFFFFFFFF if vk[3] is None else vk[3] for vk in keys]
                # The vertex colour word is GX RGBA8: red in the top byte.
                col = np.array([[(w >> 24) & 255, (w >> 16) & 255, (w >> 8) & 255, w & 255] for w in words],
                               np.uint8)
                attrs["COLOR_0"] = self.g.accessor(col, "VEC4", 34962, normalized=True)
            if mode == "model":
                jarr = np.zeros((len(keys), 4), np.uint16)
                warr = np.zeros((len(keys), 4), np.float32)
                for n, vk in enumerate(keys):
                    total = sum(w for _, w in vk[4]) or 1.0
                    for c, (j, w) in enumerate(vk[4]):
                        jarr[n, c] = joints_of[j]
                        warr[n, c] = w / total
                attrs["JOINTS_0"] = self.g.accessor(jarr, "VEC4", 34962)
                attrs["WEIGHTS_0"] = self.g.accessor(warr, "VEC4", 34962)
            idx = np.array(indices, np.uint32 if len(keys) > 65535 else np.uint16)
            prim = {"attributes": attrs, "indices": self.g.accessor(idx, "SCALAR", 34963),
                    "material": self.material(key, texture_names)}
            if targets:
                prim["targets"] = []
                for t in range(len(targets)):
                    moved = {"POSITION": self.g.accessor(
                        np.array([vk[5][t][0] for vk in keys], np.float32) - pos, "VEC3", minmax=True)}
                    if "NORMAL" in attrs:
                        tn = np.array([vk[5][t][1] if vk[5][t][1] is not None else (0.0, 1.0, 0.0) for vk in keys],
                                      np.float32)
                        lengths = np.linalg.norm(tn, axis=1, keepdims=True)
                        tn = np.where(lengths > 1e-8, tn / np.maximum(lengths, 1e-8), [0, 1, 0]).astype(np.float32)
                        moved["NORMAL"] = self.g.accessor(tn - nrm, "VEC3")
                    prim["targets"].append(moved)
            prims.append(prim)
            self.stats["triangles"] += len(tris)
        if not prims:
            return None
        self.stats["meshes"] += 1
        mesh = {"name": name, "primitives": prims}
        if targets:
            mesh["weights"] = [0.0] * len(targets)
            mesh["extras"] = {"targetNames": list(target_names)}
        index = self.g.add("meshes", mesh)
        self.vertex_sources[index] = (mode, sources)
        if targets:
            self.mesh_targets[index] = list(target_ids)
        return index

    def shape_targets(self, record, model):
        """The record's shape motions that fit this tree, and a morph target for each
        value array they key: ([(motion item, shape, records)], [(motion item, record,
        track, value array, node)], [triangle list per target])."""
        shapes = []
        for mi, mo in enumerate(record.motions):
            if isinstance(mo, ninja.ShapeMotion):
                records = shape_records(model, mo)
                if records:
                    shapes.append((mi, mo, records))
        targets, drawn = [], []
        for mi, shape, records in shapes:
            for rec, i in records:
                positions, normals = vertex_counts(model.nodes[i].model)
                for name, track in shape.nodes[rec].items():
                    if not (positions if name == "pos" else normals):
                        continue   # a normal track on a node without normals: never read
                    for _, at in track:
                        if (mi, rec, name, at) in [t[:4] for t in targets]:
                            continue
                        values = shape.values(at, positions if name == "pos" else normals)
                        morph = {i: (values, None) if name == "pos" else (None, values)}
                        targets.append((mi, rec, name, at, i))
                        drawn.append(draw_tree(model, morph)[0])
        return shapes, targets, drawn

    def shape_animations(self, record, ri, ref_index, shapes, targets, meshes):
        """A morph weight animation per shape motion. meshes: [(glTF node, [target
        index])] for the nodes whose meshes have targets."""
        for mi, shape, records in shapes:
            frames = max(1, shape.frames)
            times = self.g.accessor(np.arange(frames, dtype=np.float32) / self.fps, "SCALAR", minmax=True)
            per_frame = [shape_weights(shape, records, float(f)) for f in range(frames)]
            channels, samplers = [], []
            for gl_node, used in meshes:
                if not any(targets[t][0] == mi for t in used):
                    continue
                out = np.array([[w.get(targets[t][1:4], 0.0) if targets[t][0] == mi else 0.0 for t in used]
                                for w in per_frame], np.float32).reshape(-1)
                samplers.append({"input": times, "output": self.g.accessor(out, "SCALAR"), "interpolation": "LINEAR"})
                channels.append({"sampler": len(samplers) - 1, "target": {"node": gl_node, "path": "weights"}})
            if not channels:
                continue
            self.g.add("animations", {"name": f"{record.name}.shape{mi}.model{ref_index}", "channels": channels,
                                      "samplers": samplers,
                                      "extras": {"record": ri, "shape": mi, "model_reference": ref_index,
                                                 "frames": shape.frames, "type": shape.type,
                                                 "channels": shape.channels, "fps": self.fps}})
            self.stats["shape_animations"] += 1

    def model(self, ref, record, ref_index, ri=None):
        """Nodes for one model reference; returns the root node index and the tree's
        node indices."""
        model = ref.model
        names = None
        if ref.textures is not None:
            names = ref.textures.names
        elif record.textures is not None:
            names = record.textures.names
        triangles, world, rigid = draw_tree(model)
        shapes, targets, drawn = self.shape_targets(record, model)
        target_names = [f"shape{mi}.{'vertices' if name == 'pos' else 'normals'}.node{i}.key"
                        f"{[a for _, a in next(s for s in shapes if s[0] == mi)[1].nodes[rec][name]].index(at)}"
                        for mi, rec, name, at, i in targets]
        morphed = []
        gl_nodes = []
        for i, node in enumerate(model.nodes):
            t, r, s = node_rest(node)
            gn = {"name": f"{record.name}.{ref_index}.node{i}", "translation": t, "rotation": r, "scale": s,
                  "extras": {"ninja_flags": node.flags}}
            gl_nodes.append(self.g.add("nodes", gn))
        for i, node in enumerate(model.nodes):
            kids = [gl_nodes[c] for c in node.children]
            if kids:
                self.g.j["nodes"][gl_nodes[i]]["children"] = kids
        roots = [gl_nodes[i] for i, n in enumerate(model.nodes) if n.parent is None]
        holder = self.g.add("nodes", {"name": f"{record.name}.{ref_index}", "children": roots,
                                      "extras": {"model_reference": ref_index}})
        if rigid:
            by_node = OrderedDict()
            for n, tri in enumerate(triangles):
                by_node.setdefault(tri.node, []).append(n)
            for i, members in by_node.items():
                used = [t for t, target in enumerate(targets) if target[4] == i]
                mesh = self.mesh([triangles[n] for n in members], names, "local",
                                 name=f"{record.name}.{ref_index}.node{i}",
                                 targets=[[drawn[t][n] for n in members] for t in used],
                                 target_names=[target_names[t] for t in used],
                                 target_ids=[targets[t] for t in used])
                if mesh is not None:
                    self.g.j["nodes"][gl_nodes[i]]["mesh"] = mesh
                    if used:
                        morphed.append((gl_nodes[i], used))
        else:
            joints_of = {i: i for i in range(len(model.nodes))}
            used = list(range(len(targets)))
            mesh = self.mesh(triangles, names, "model", world, joints_of, name=f"{record.name}.{ref_index}",
                             targets=drawn, target_names=target_names, target_ids=targets)
            if mesh is not None:
                ibm = np.array([np.linalg.inv(world[i]).T.reshape(16) for i in range(len(model.nodes))],
                               np.float32)
                skin = self.g.add("skins", {"joints": gl_nodes, "skeleton": roots[0],
                                            "inverseBindMatrices": self.g.accessor(ibm, "MAT4")})
                self.stats["skins"] += 1
                mesh_node = self.g.add("nodes", {"name": f"{record.name}.{ref_index}.skinned", "mesh": mesh,
                                                 "skin": skin})
                self.g.j["nodes"][holder]["children"].append(mesh_node)
                if used:
                    morphed.append((mesh_node, used))
        if morphed:
            self.shape_animations(record, ri, ref_index, shapes, targets, morphed)
        return holder, model, gl_nodes

    def animation(self, name, model, gl_nodes, motion, where):
        frames = max(1, motion.frames)
        times = np.arange(frames, dtype=np.float32) / self.fps
        samples = [sample_motion(model, motion, float(f)) for f in range(frames)]
        tacc = self.g.accessor(times, "SCALAR", minmax=True)
        channels, samplers = [], []
        # A channel for each track the motion has, and none for the rest: a node the
        # motion leaves alone keeps the rest pose of whichever tree plays it.
        record_of = {node: k for k, node in enumerate(motion_nodes(model))}
        for i in range(len(model.nodes)):
            if i not in record_of or record_of[i] >= len(motion.nodes):
                continue
            tracks = motion.nodes[record_of[i]]
            for path, idx, kind in (("translation", 0, "VEC3"), ("rotation", 1, "VEC4"), ("scale", 2, "VEC3")):
                if not any(name in tracks for name in {"translation": ("pos",), "rotation": ("ang", "quat"),
                                                      "scale": ("scale",)}[path]):
                    continue
                values = np.array([s[i][idx] for s in samples], np.float32)
                if path == "rotation":
                    # Keep neighbouring quaternions on the same side, for slerp.
                    for f in range(1, len(values)):
                        if np.dot(values[f], values[f - 1]) < 0:
                            values[f] = -values[f]
                samplers.append({"input": tacc, "output": self.g.accessor(values, kind), "interpolation": "LINEAR"})
                channels.append({"sampler": len(samplers) - 1, "target": {"node": gl_nodes[i], "path": path}})
        if not channels:
            return
        self.g.add("animations", {"name": name, "channels": channels, "samplers": samplers,
                                  "extras": {"record": where[0], "motion": where[1], "model_reference": where[2],
                                             "frames": motion.frames, "type": motion.type,
                                             "interpolation": motion.interpolation, "fps": self.fps}})
        self.stats["animations"] += 1

    @staticmethod
    def rest_of(model, i):
        return node_rest(model.nodes[i])

    def camera(self, name, cam, parent_children, where=None):
        frames = max(1, cam.frames)
        if not cam.tracks.get(0) or not cam.tracks.get(6):
            return
        eyes, rots = [], []
        for f in range(frames):
            eye, target = camera_at(cam, f)
            eyes.append(eye)
            rots.append(look_at(eye, target))
        for f in range(1, frames):
            if np.dot(rots[f], rots[f - 1]) < 0:
                rots[f] = [-c for c in rots[f]]
        # ship_scripted_camera sets a 60 degree field of view.
        cam_index = self.g.add("cameras", {"type": "perspective", "name": name,
                                           "perspective": {"yfov": math.radians(60.0), "znear": 1.0,
                                                           "zfar": 100000.0, "aspectRatio": 4 / 3}})
        node = self.g.add("nodes", {"name": name, "camera": cam_index, "translation": eyes[0], "rotation": rots[0],
                                    "extras": {"channels": cam.channels, "flags": cam.flags, "frames": cam.frames,
                                               **({"record": where[0], "camera": where[1]} if where else {})}})
        parent_children.append(node)
        times = self.g.accessor(np.arange(frames, dtype=np.float32) / self.fps, "SCALAR", minmax=True)
        samplers = [{"input": times, "output": self.g.accessor(np.array(eyes, np.float32), "VEC3"),
                     "interpolation": "LINEAR"},
                    {"input": times, "output": self.g.accessor(np.array(rots, np.float32), "VEC4"),
                     "interpolation": "LINEAR"}]
        anim = {"name": name, "samplers": samplers,
                "channels": [{"sampler": 0, "target": {"node": node, "path": "translation"}},
                             {"sampler": 1, "target": {"node": node, "path": "rotation"}}]}
        if where:
            # Which record's which motion list item (record names repeat), for import.
            anim["extras"] = {"record": where[0], "camera": where[1], "frames": cam.frames}
        self.g.add("animations", anim)
        self.stats["cameras"] += 1

    def build(self):
        scene_nodes = []
        for ri, record in enumerate(self.mf.records):
            if record.name in self.without:
                continue
            children = []
            trees = []
            for k, ref in enumerate(record.models):
                if ref is None or ref.model is None:
                    continue
                holder, model, gl_nodes = self.model(ref, record, k, ri)
                children.append(holder)
                trees.append((k, model, gl_nodes))
            for mi, mo in enumerate(record.motions):
                if isinstance(mo, ninja.Motion):
                    for k, model, gl_nodes in trees:
                        if len(motion_nodes(model)) == len(mo.nodes):
                            self.animation(f"{record.name}.motion{mi}.model{k}", model, gl_nodes, mo,
                                           (ri, mi, k))
                elif isinstance(mo, ninja.CameraMotion):
                    self.camera(f"{record.name}.camera{mi}", mo, children, (ri, mi))
            rot = [r * 65536.0 / 360.0 for r in record.rotation]
            node = {"name": record.name or f"record{ri}", "translation": record.position,
                    "rotation": euler_quat(rot, False), "scale": record.scale,
                    "extras": {"record": ri, "local_id": record.local_id, "key": record.key,
                               "rotation_degrees": record.rotation}}
            if children:
                node["children"] = children
            scene_nodes.append(self.g.add("nodes", node))
        self.g.add("scenes", {"name": self.label, "nodes": scene_nodes})
        self.g.j["scene"] = 0
        return self.g.glb()


def camera_at(cam, frame):
    """(eye, target) of a camera motion at a whole frame, as motion_sample_camera gives
    them: the eye interpolated (a spline with flags 0x40), the target stepped (key
    frame * count / frame count)."""
    frames = max(1, cam.frames)
    target_track = cam.tracks[6]
    eye = sample_vector(cam.tracks[0], float(frame), cam.spline)
    index = min(len(target_track) - 1, int(frame * (len(target_track) / frames)))
    return eye, list(target_track[index][1])


def look_at(eye, target):
    """The rotation that points a glTF camera (looking down -Z, +Y up) from eye at
    target, level (the game's cameras have no roll here)."""
    f = np.array(target, float) - np.array(eye, float)
    n = np.linalg.norm(f)
    if n < 1e-9:
        return [0.0, 0.0, 0.0, 1.0]
    f /= n
    up = np.array([0.0, 1.0, 0.0])
    if abs(np.dot(f, up)) > 0.999:
        up = np.array([0.0, 0.0, 1.0])
    right = np.cross(f, up)
    right /= np.linalg.norm(right)
    true_up = np.cross(right, f)
    m = np.identity(4)
    m[:3, 0] = right
    m[:3, 1] = true_up
    m[:3, 2] = -f
    return quat_of(m)


def export(mf, label, **kw):
    e = Exporter(mf, label, **kw)
    return e.build(), e.stats
