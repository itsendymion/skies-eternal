"""Read the game's model files (.mld, and the .mlk/.sml archives of them) from the disc.

Everything here reads the disc's big-endian bytes directly, as the console does; the
layouts are the ones src/formats/model_data.c documents and converts for the port, and
the meaning of each field is the one the game's drawers give it (src/engine/render:
chunk_cpu.c, vertex_transform.c, strips_direct.c, material.c, motion.c, matrix.c).

  ModelFile(data)       a model file: its records, their models, motions and cameras,
                        its ground collision, and its texture archive
  archive_members(data) the model files in a .mlk / .sml archive, by key

The parsed structures keep every value the drawers read, so the glTF writer
(gltf_export.py) can draw them as the game does and the reader of a glTF
(gltf_import.py) can write them back.
"""

import struct

import numpy as np

# --- AKLZ ---------------------------------------------------------------------------------


_AKLZ_C = r"""
#include <string.h>
long aklz(const unsigned char *in, long n, unsigned char *out, long size) {
    unsigned char window[4096];
    long i = 16, o = 0;
    unsigned pos = 0xFEE;
    memset(window, 0, sizeof window);
    while (o < size && i < n) {
        unsigned flags = in[i++];
        for (int bit = 0; bit < 8 && o < size && i < n; bit++) {
            if (flags >> bit & 1) {
                out[o++] = window[pos] = in[i++];
                pos = (pos + 1) & 0xFFF;
            } else {
                unsigned low, high, offset, k;
                if (i + 1 >= n) return o;
                low = in[i]; high = in[i + 1]; i += 2;
                offset = low | (high & 0xF0) << 4;
                for (k = 0; k < (high & 0xF) + 3 && o < size; k++) {
                    unsigned char b = window[(offset + k) & 0xFFF];
                    out[o++] = window[pos] = b;
                    pos = (pos + 1) & 0xFFF;
                }
            }
        }
    }
    return o;
}
"""
_aklz_lib = None


def _aklz_native():
    """The decoder above, compiled once with the system C compiler into the user's cache
    (a hundred times faster than Python); None when there is no compiler."""
    global _aklz_lib
    if _aklz_lib is None:
        import ctypes
        import hashlib
        import os
        import subprocess
        import tempfile
        _aklz_lib = False
        cache = os.path.join(os.path.expanduser("~"), ".cache", "skies-models")
        lib = os.path.join(cache, "aklz-" + hashlib.sha1(_AKLZ_C.encode()).hexdigest()[:12] + ".so")
        try:
            if not os.path.exists(lib):
                os.makedirs(cache, exist_ok=True)
                with tempfile.TemporaryDirectory() as tmp:
                    src = os.path.join(tmp, "aklz.c")
                    with open(src, "w") as f:
                        f.write(_AKLZ_C)
                    subprocess.run(["cc", "-O2", "-shared", "-fPIC", "-o", lib + ".tmp", src], check=True,
                                   capture_output=True)
                    os.replace(lib + ".tmp", lib)
            dll = ctypes.CDLL(lib)
            dll.aklz.restype = ctypes.c_long
            dll.aklz.argtypes = [ctypes.c_char_p, ctypes.c_long, ctypes.c_char_p, ctypes.c_long]
            _aklz_lib = dll
        except (OSError, subprocess.SubprocessError):
            _aklz_lib = False
    return _aklz_lib or None


def aklz(data):
    """AKLZ (src/engine/resource/aklz.c): "AKLZ", magic 0x7E3F5164, version, big-endian
    unpacked size, then LZSS with flag bytes read LSB first (1 = literal), 12-bit offsets
    into a 4 KB window that starts zeroed with its write position at 0xFEE, lengths
    3..18. Data without the tag is returned as it is."""
    if data[:4] != b"AKLZ":
        return data
    size = struct.unpack(">I", data[12:16])[0]
    native = _aklz_native()
    if native is not None:
        import ctypes
        out = ctypes.create_string_buffer(size)
        got = native.aklz(bytes(data), len(data), out, size)
        return out.raw[:got]
    window = bytearray(4096)
    pos = 0xFEE
    out = bytearray()
    i = 16
    n = len(data)
    while len(out) < size and i < n:
        flags = data[i]
        i += 1
        for bit in range(8):
            if len(out) >= size or i >= n:
                break
            if flags >> bit & 1:
                byte = data[i]
                i += 1
                out.append(byte)
                window[pos] = byte
                pos = (pos + 1) & 0xFFF
            else:
                low, high = data[i], data[i + 1]
                i += 2
                offset = low | (high & 0xF0) << 4
                for k in range((high & 0xF) + 3):
                    byte = window[(offset + k) & 0xFFF]
                    out.append(byte)
                    window[pos] = byte
                    pos = (pos + 1) & 0xFFF
    return bytes(out)


class Malformed(Exception):
    pass


class Reader:
    def __init__(self, data):
        self.data = data

    def check(self, offset, size):
        if offset < 0 or offset + size > len(self.data):
            raise Malformed(f"read of {size} bytes at {offset:#x} past the end ({len(self.data):#x})")

    def u32(self, o):
        self.check(o, 4)
        return struct.unpack_from(">I", self.data, o)[0]

    def s32(self, o):
        self.check(o, 4)
        return struct.unpack_from(">i", self.data, o)[0]

    def u16(self, o):
        self.check(o, 2)
        return struct.unpack_from(">H", self.data, o)[0]

    def s16(self, o):
        self.check(o, 2)
        return struct.unpack_from(">h", self.data, o)[0]

    def f32(self, o):
        self.check(o, 4)
        return struct.unpack_from(">f", self.data, o)[0]

    def floats(self, o, n):
        self.check(o, 4 * n)
        return list(struct.unpack_from(f">{n}f", self.data, o))

    def words(self, o, n):
        self.check(o, 4 * n)
        return list(struct.unpack_from(f">{n}I", self.data, o))

    def cstring(self, o, limit=0x100):
        self.check(o, 1)
        end = self.data.find(b"\0", o, o + limit)
        if end < 0:
            end = min(len(self.data), o + limit)
        return self.data[o:end].decode("latin-1")


# --- Ninja chunk models ("NJCM") ------------------------------------------------------------

# Vertex chunk types the drawers handle (chunk_cpu_transform_vertices_plain and its
# siblings), with the size of a source record in words and what it holds.
VERTEX_TYPES = {
    0x22: (3, "pos"),             # vertex_transform_packed_points: 12-byte points
    0x23: (4, "pos+word"),        # vertex_transform_points: point and a colour/uv word
    0x24: (4, "pos+word"),        # vertex_transform_points_copy
    0x29: (6, "pos+nrm"),         # vertex_transform_position_normal_pairs
    0x2A: (7, "pos+nrm+word"),    # vertex_transform_position_normal_records_copy: colour/uv word
    0x2B: (7, "pos+nrm+word"),    # vertex_transform_position_normal_records: a user word
    0x2C: (7, "pos+nrm+weight"),  # vertex_transform_weighted: index and weight word
}

# The weight scale (lbl_80347ED8) the game draws with: boot sets 1/255 (boot.c,
# chunk_cpu_set_word_7ed8) over setup.c's 1/65535 (lbl_8034D29C). The disc's weights are
# 8-bit fractions whose shares add up to 255 (127 + 128, 26 + 230, ...).
WEIGHT_ONE = 255
WEIGHT_SCALE = 1.0 / WEIGHT_ONE


class VertexChunk:
    """One vertex chunk: {u32 header: type in the low byte, flags in bits 8-15, size in
    words in the high half; u32: index offset in the low half, count in the high half;
    records}."""

    def __init__(self, r, offset):
        header = r.u32(offset)
        arg = r.u32(offset + 4)
        self.offset = offset
        self.type = header & 0xFF
        self.flags = (header >> 8) & 0xFF  # 0x2C: bits 8-15 non-zero accumulate
        self.words = header >> 16
        self.index = arg & 0xFFFF
        self.count = arg >> 16
        if self.type not in VERTEX_TYPES:
            raise Malformed(f"vertex chunk type {self.type:#x} at {offset:#x}")
        stride = VERTEX_TYPES[self.type][0]
        self.stride = stride
        r.check(offset + 8, 4 * stride * self.count)
        if self.words < 1 + stride * self.count:
            raise Malformed(f"vertex chunk at {offset:#x} shorter than its records")
        self.records = []
        for k in range(self.count):
            base = offset + 8 + 4 * stride * k
            pos = r.floats(base, 3)
            nrm = r.floats(base + 12, 3) if stride >= 6 else None
            word = r.u32(base + 4 * (stride - 1)) if stride in (4, 7) else None
            self.records.append((pos, nrm, word))
        self.size = 4 * (self.words + 1)


class Strip:
    def __init__(self, reversed_, corners):
        self.reversed = reversed_      # a negative count: the first triangle's winding flipped
        self.corners = corners         # [(buffer index, (u, v) raw s16 pair or None, extra units)]


class PolyOp:
    """One entry of a polygon list, in the order the walker meets them."""

    def __init__(self, kind, word, **fields):
        self.kind = kind   # "null", "blend", "cache", "recall", "texture", "material", "strip"
        self.word = word   # the header unit
        self.__dict__.update(fields)


def parse_polygon_list(r, offset):
    """Walk a polygon list as chunk_cpu_walk_strips_plain does; returns the ops, with the
    list cached by op 4 kept whole (the walker returns there; op 5 draws the cache)."""
    ops = []
    cursor = offset
    while True:
        word = r.u16(cursor)
        cursor += 2
        if word == 0xFF:
            ops.append(PolyOp("end", word))
            break
        op = word & 0xFF
        if op < 8:
            if op == 1:
                ops.append(PolyOp("blend", word))
            elif op == 4:
                ops.append(PolyOp("cache", word, slot=(word >> 8) & 0xFF))
            elif op == 5:
                ops.append(PolyOp("recall", word, slot=(word >> 8) & 0xFF))
            else:
                ops.append(PolyOp("null", word))
            continue
        if op < 0x10:
            unit = r.u16(cursor)
            cursor += 2
            following = None
            if r.u16(cursor) & 0x18:
                following = [r.u16(cursor + 2 * i) for i in range(8)]
                cursor += 16
            ops.append(PolyOp("texture", word, unit=unit, following=following))
            continue
        if op < 0x40:
            count = r.s16(cursor)
            cursor += 2
            values = [r.u16(cursor + 2 * i) for i in range(count)]
            cursor += 2 * count
            ops.append(PolyOp("material", word, values=values))
            continue
        length = r.u16(cursor)
        header = r.u16(cursor + 2)
        body = cursor + 4
        nxt = cursor + 2 * (length + 1)
        r.check(cursor, 2 * (length + 1))
        strips = None
        raw = None
        if op <= 0x42:
            extra = (header >> 14) & 3
            uv = op != 0x40
            units = 1 + extra + (2 if uv else 0)
            strips = []
            c = body
            for _ in range(header & 0x3FFF):
                count = r.s16(c)
                c += 2
                corners = []
                for _ in range(abs(count)):
                    index = r.u16(c)
                    pair = (r.s16(c + 2), r.s16(c + 4)) if uv else None
                    extras = tuple(r.u16(c + 2 * (3 if uv else 1) + 2 * e) for e in range(extra))
                    corners.append((index, pair, extras))
                    c += 2 * units
                strips.append(Strip(count < 0, corners))
            if c > nxt:
                raise Malformed(f"strip chunk at {cursor - 2:#x} runs past its length")
        else:
            raw = r.data[cursor:nxt]
        ops.append(PolyOp("strip", word, op=op, header=header, strips=strips, raw=raw,
                          length=length))
        cursor = nxt
    return ops, cursor


class ChunkModel:
    """NJS_CNK_MODEL: vertex list, polygon list, bounding sphere."""

    def __init__(self, r, base, offset):
        self.offset = offset
        vlist, plist = r.u32(offset), r.u32(offset + 4)
        self.center = r.floats(offset + 8, 3)
        self.radius = r.f32(offset + 20)
        self.vertex_chunks = []
        self.vlist_offset = base + vlist if vlist else None
        self.plist_offset = base + plist if plist else None
        if vlist:
            cursor = base + vlist
            while True:
                header = r.u32(cursor)
                if header & 0xFF == 0xFF:
                    break
                chunk = VertexChunk(r, cursor)
                self.vertex_chunks.append(chunk)
                cursor += chunk.size
        self.polygons = None
        if plist:
            self.polygons, _ = parse_polygon_list(r, base + plist)


class Node:
    """An object tree node (0x34 bytes, 0x38 with flag 0x400): flags (1/2/4 no
    position/rotation/scale, 8 hidden, 0x10 no children, 0x20 the other angle order,
    0x40 no motion, 0x400 quaternion, 0x800 save / 0x1000 load the matrix), model,
    position, angles (s32, 0x10000 a turn) or quaternion x/y/z with w at +0x34, scale."""

    def __init__(self, r, base, offset, parent):
        self.offset = offset
        self.parent = parent
        self.flags = r.u32(offset)
        model = r.u32(offset + 4)
        self.pos = r.floats(offset + 8, 3)
        self.angles = [r.s32(offset + 0x14 + 4 * i) for i in range(3)]
        self.quat = r.floats(offset + 0x14, 3)
        self.scale = r.floats(offset + 0x20, 3)
        self.child_offset = r.u32(offset + 0x2C)
        self.sibling_offset = r.u32(offset + 0x30)
        self.quat_w = r.f32(offset + 0x34) if self.flags & 0x400 else None
        self.model_offset = base + model if model else None
        self.model = None
        self.children = []


class NinjaModel:
    """An "NJCM" chunk: an object tree whose offsets count from the chunk body."""

    def __init__(self, r, body, end):
        self.body = body
        self.end = end
        self.nodes = []       # depth first, as the walkers visit them
        models = {}

        def walk(offset, parent, depth):
            while True:
                if depth > 256 or len(self.nodes) > 4096:
                    raise Malformed("object tree too deep")
                node = Node(r, body, offset, parent)
                index = len(self.nodes)
                self.nodes.append(node)
                if parent is not None:
                    self.nodes[parent].children.append(index)
                if node.model_offset is not None:
                    if node.model_offset not in models:
                        models[node.model_offset] = ChunkModel(r, body, node.model_offset)
                    node.model = models[node.model_offset]
                if node.child_offset:
                    walk(body + node.child_offset, index, depth + 1)
                if not node.sibling_offset:
                    return
                offset = body + node.sibling_offset

        walk(body, None, 0)
        self.models = models


class TextureList:
    """An "NJTL" list, or a record's own list: {u32 names; u32 count}, names 12 bytes
    each {u32 file name; u32 attributes; u32 texture}. `base` is what the offsets count
    from (the chunk body, or the file for a record's list)."""

    def __init__(self, r, at, base):
        names, count = r.u32(at), r.u32(at + 4)
        self.names = []
        self.attributes = []
        if names == 0 or count > 0x10000:
            return
        for i in range(count):
            entry = base + names + 12 * i
            self.names.append(r.cstring(base + r.u32(entry)))
            self.attributes.append(r.u32(entry + 4))


class Motion:
    """An "NMDM" motion: {u32 node data; u32 frame count; u16 type; u16 interpolation},
    per node {u32 keys[n]; u32 counts[n]} (n = interpolation & ~0xC0), keys {u32 frame;
    values}. Channels in this order, by type: 0x1 position (f32[3]), 0x2 angles
    (s32[3]) / 0x20 s16 angles / 0x2000 quaternion (f32[4]), 0x4 scale (f32[3]), 0x8
    or 0x40 a vector (skipped by the drawers), 0x8000 visibility (s16, nearest key).
    Interpolation 0x40/0x80 picks the spline readers."""

    CHANNELS = [(0x1, "pos", "f", 3), (0x2, "ang", "i", 3), (0x20, "ang16", "h", 3),
                (0x2000, "quat", "f", 4), (0x4, "scale", "f", 3), (0x8, "vec", "f", 3),
                (0x40, "vec2", "f", 3), (0x8000, "flag", "h", 1), (0x80, "c80", "h", 1),
                (0x100, "c100", "h", 1)]

    def __init__(self, r, body, end, nodes=None):
        self.body = body
        nodes_at = r.u32(body)
        self.frames = r.u32(body + 4)
        self.type = r.u16(body + 8)
        self.interpolation = r.u16(body + 10)
        n = self.interpolation & ~0xC0
        self.channel_count = n
        self.spline = (self.interpolation & 0xC0) != 0
        present = [c for c in self.CHANNELS if self.type & c[0]]
        # The readers take channels in the order above; channel slots are n per node.
        self.layout = present
        node_data = body + nodes_at
        self.node_data = node_data
        # The motion does not store its node count: the walk takes one node record per
        # tree node. The records run from the node data to the next key array or the
        # chunk's end (the key arrays come before them in the files seen).
        if nodes is None:
            limit = end
            for slot_keys in (r.words(node_data, n),):
                for k in slot_keys:
                    if k and body + k > node_data:
                        limit = min(limit, body + k)
            nodes = max(0, (limit - node_data) // (8 * n)) if n else 0
            # Every key word of a node record points inside the chunk, before the records.
            for i in range(nodes):
                keys = r.words(node_data + 8 * n * i, n)
                if any(k and not (0 < k < end - body) for k in keys):
                    nodes = i
                    break
        self.nodes = []
        for i in range(nodes):
            record = node_data + 8 * n * i
            keys = r.words(record, n)
            counts = r.words(record + 4 * n, n)
            node = {}
            for slot, (bit, name, fmt, width) in enumerate(present[:n]):
                if not keys[slot]:
                    continue
                stride = 4 + 4 * width if fmt in "if" else 2 + 2 * width
                if name in ("ang16", "flag", "c80", "c100"):
                    raise Malformed(f"motion with 16-bit keys ({name}) at {body:#x}")
                at = body + keys[slot]
                track = []
                for k in range(counts[slot]):
                    frame = r.u32(at + stride * k)
                    if fmt == "f":
                        values = r.floats(at + stride * k + 4, width)
                    else:
                        values = [r.s32(at + stride * k + 4 + 4 * j) for j in range(width)]
                    track.append((frame, values))
                node[name] = track
            self.nodes.append(node)


class ShapeMotion:
    """An "NSSM" shape motion (shape_setup_record, shape_morph_model): {u32 node records;
    u32 frame count; u16 type; u16 channels}. Type 0x10 gives each node a vertex track,
    0x20 a normal track (in that order); `channels & ~0xC0` is the tracks per node. A
    node record {u32 keys[n]; u32 counts[n]} for each tree node without flag 0x80, in
    walk order (a node without a model, or hidden, steps past its record). A key is
    {u32 frame; u32 value array}: the value array holds a position (or normal) for every
    vertex record of the node's vertex list, chunk after chunk (vertex chunks 0x22 to
    0x2C), and the game blends the two keys around the frame linearly
    (motion_find_keys_32bit: past the last key it blends toward the first).

    nodes: per record {"pos"|"nrm": [(frame, value array offset in the file)]}; values()
    reads an array once the vertex count is known."""

    def __init__(self, r, body, end):
        self.r = r
        self.body = body
        nodes_at = r.u32(body)
        self.frames = r.u32(body + 4)
        self.type = r.u16(body + 8)
        self.channels = r.u16(body + 10)
        self.interpolation = self.channels
        names = [name for bit, name in ((0x10, "pos"), (0x20, "nrm")) if self.type & bit]
        n = self.channels & ~0xC0 & 0xFFFF
        self.tracks_per_node = n
        self.nodes = []
        if not n or not nodes_at:
            return
        node_data = body + nodes_at
        # The header does not give the node count: records run until one would overlap
        # the key or value arrays they point at, or holds a word that points outside.
        limit = end
        i = 0
        while node_data + 8 * n * (i + 1) <= limit:
            record = node_data + 8 * n * i
            keys = r.words(record, n)
            counts = r.words(record + 4 * n, n)
            if any(k and not (0 < k < end - body) for k in keys) or any(c > 0xFFFF for c in counts):
                break
            node = {}
            bad = False
            for slot in range(n):
                if not keys[slot]:
                    continue
                at = body + keys[slot]
                if at + 8 * counts[slot] > end:
                    bad = True
                    break
                if at >= node_data:
                    limit = min(limit, at)
                track = []
                for k in range(counts[slot]):
                    frame, value = r.u32(at + 8 * k), r.u32(at + 8 * k + 4)
                    if not 0 < value < end - body:
                        bad = True
                        break
                    if body + value >= node_data:
                        limit = min(limit, body + value)
                    track.append((frame, body + value))
                if bad:
                    break
                if slot < len(names):
                    node[names[slot]] = track
            if bad or record + 8 * n > limit:
                break
            self.nodes.append(node)
            i += 1

    def values(self, at, count):
        """count (x, y, z) triples of a value array."""
        return np.array(self.r.floats(at, 3 * count), float).reshape(count, 3)


class CameraMotion:
    """An "NCAM" camera motion (motion_sample_camera, ship_scripted_camera): the motion
    header {u32 node data; u32 frame count; u16 channel mask; u16 flags}, then the key
    array words of the node's `flags & 0xF` tracks and their key counts. Each channel set
    in the mask (0..11, in order) takes the next track. Channel 0 is the eye ({u32 frame;
    f32 x, y, z}, interpolated, spline with flags 0x40), 6 the target (16-byte keys, the
    vector at +4, stepped: key frame * count / frame count), 7 and 8 {u32 frame; s32
    value} (stepped; ship_scripted_camera ignores them). Other channels have no reader."""

    def __init__(self, r, body, end):
        nodes_at = r.u32(body)
        self.frames = r.u32(body + 4)
        self.channels = r.u16(body + 8)
        self.flags = r.u16(body + 10)
        self.spline = (self.flags >> 6) & 1
        n = self.flags & 0xF
        node = body + nodes_at
        keys = r.words(node, n)
        counts = r.words(node + 4 * n, n)
        self.tracks = {}
        slot = 0
        for channel in range(12):
            if not self.channels & (1 << channel):
                continue
            if slot >= n:
                break
            if keys[slot]:
                at = body + keys[slot]
                track = []
                if channel in (0, 6):
                    for k in range(counts[slot]):
                        track.append((r.u32(at + 16 * k), r.floats(at + 16 * k + 4, 3)))
                elif channel in (7, 8):
                    for k in range(counts[slot]):
                        track.append((r.u32(at + 8 * k), [r.s32(at + 8 * k + 4)]))
                else:
                    track = None
                self.tracks[channel] = track
            slot += 1


def pof0_chunk(r, chunk):
    """A Ninja chunk with a POF0 stream: {tag; u32 length; body}. Returns (tag, body,
    end)."""
    tag = r.data[chunk:chunk + 4]
    length = r.u32(chunk + 4)
    body = chunk + 8
    r.check(body, length)
    return tag, body, body + length


def parse_chunk(r, chunk):
    tag, body, end = pof0_chunk(r, chunk)
    if tag == b"NJCM":
        return NinjaModel(r, body, end)
    if tag == b"NJTL":
        return TextureList(r, body, body)
    if tag == b"NMDM":
        return Motion(r, body, end)
    if tag == b"NSSM":
        return ShapeMotion(r, body, end)
    if tag == b"NCAM":
        return CameraMotion(r, body, end)
    return tag


# --- Model files ----------------------------------------------------------------------------


class ModelRef:
    """A +0x14 list item: the model wrapper {s32 NJCM offset; flags; s32 NJTL offset;
    extra} (model_file_resolve_chunk), offsets from the item."""

    def __init__(self, r, at):
        self.offset = at
        self.njcm = r.s32(at)
        self.flags = r.u32(at + 4)
        self.njtl = r.s32(at + 8)
        self.extra = r.u32(at + 12)
        self.model = None
        self.textures = None
        if self.flags & 0x80000000:
            return
        self.model = parse_chunk(r, at + self.njcm)
        if not isinstance(self.model, NinjaModel):
            raise Malformed(f"model reference at {at:#x} names a {self.model!r} chunk")
        if self.njtl:
            tl = parse_chunk(r, at + self.njtl)
            if isinstance(tl, TextureList):
                self.textures = tl


class Record:
    """A 0x68-byte record: local id, key, lists at +0x08 (linked records), +0x0C
    (records shown with it), +0x10 (parameters), +0x14 (models), +0x18 (ground
    collision), +0x1C (motions, cameras, shape motions), +0x20 texture list, name at
    +0x24, position, rotation (degrees) and scale at +0x44."""

    def __init__(self, r, at):
        self.offset = at
        self.local_id = r.u32(at)
        self.key = r.u32(at + 4)
        self.lists = [r.u32(at + 8 + 4 * i) for i in range(6)]
        self.texture_list_at = r.u32(at + 0x20)
        self.name = r.cstring(at + 0x24, 0x20)
        self.position = r.floats(at + 0x44, 3)
        self.rotation = r.floats(at + 0x50, 3)
        self.scale = r.floats(at + 0x5C, 3)
        self.models = []
        self.collision = []
        self.motions = []
        self.textures = None
        self.parameters = None
        if self.texture_list_at:
            self.textures = TextureList(r, self.texture_list_at, 0)
        for slot, offset in enumerate(self.lists):
            if not offset:
                continue
            count = r.s32(offset)
            if count <= 0:
                continue
            if count > 0x10000:
                raise Malformed(f"record list count {count} at {offset:#x}")
            items = r.words(offset + 4, count)
            if slot == 2:
                self.parameters = items
            elif slot == 3:
                self.models = [ModelRef(r, i) if i else None for i in items]
            elif slot == 4:
                self.collision = [r.data[i:i + 4] for i in items if i]
            elif slot == 5:
                self.motions = [parse_chunk(r, i) if i else None for i in items]
            else:
                setattr(self, ("links", "shown")[slot], items)


class Texture:
    def __init__(self, name, gindex, fmt, flags, width, height, image, texels):
        self.name = name
        self.global_index = gindex
        self.format = fmt
        self.flags = flags
        self.width = width
        self.height = height
        self.image = image      # the whole GVR image
        self.texels = texels    # offset of the texels (after an internal palette) in it


def parse_gvr(image):
    """(global index, format word, width, height, payload offset) of one GVR image."""
    pos = 0
    gindex = None
    while pos + 8 <= len(image):
        tag = image[pos:pos + 4]
        if tag in (b"GCIX", b"GBIX"):
            (length,) = struct.unpack_from("<I", image, pos + 4)
            if length > 0x100:
                return None
            (gindex,) = struct.unpack_from(">I", image, pos + 8)
            pos += 8 + length
            continue
        if tag == b"GVRT":
            word, width, height = struct.unpack_from(">IHH", image, pos + 8)
            return gindex, word, width, height, pos + 0x10
        return None
    return None


def texture_archive(data):
    """The texture archive a model file ends in (texture_data.c): entries {char
    name[0x20]; u32; u32; u32 size}, zero bytes, then the GVR images in order."""
    out = []
    if len(data) < 0x14:
        return out
    (table,) = struct.unpack_from(">I", data, 0x10)
    if table == 0 or table + 4 > len(data):
        return out
    (count,) = struct.unpack_from(">I", data, table)
    if count == 0 or count > 4096 or table + 4 + count * 0x2C > len(data):
        return out
    entries = []
    for k in range(count):
        off = table + 4 + k * 0x2C
        name = data[off:off + 0x20].split(b"\0", 1)[0].decode("latin-1")
        (size,) = struct.unpack_from(">I", data, off + 0x28)
        entries.append((name, size))
    pos = table + 4 + count * 0x2C
    while pos < len(data) and data[pos] == 0:
        pos += 1
    for name, size in entries:
        image = data[pos:pos + size]
        pos += size
        parsed = parse_gvr(image)
        if parsed is None:
            out.append(Texture(name, None, None, None, 0, 0, image, None))
            continue
        gindex, word, width, height, start = parsed
        fmt = word & 0xFF
        flags = (word >> 8) & 0xFF
        texels = start
        if fmt in (8, 9) and flags & 0x08:
            texels += (16 if fmt == 8 else 256) * 2
        out.append(Texture(name, gindex, fmt, flags, width, height, image, texels))
    return out


class ModelFile:
    """A model file: header {s32 record count; u32 records; u32; u32; u32 texture table;
    "NMLD"}, the records, the chunks, then the texture archive."""

    def __init__(self, data, name=""):
        self.name = name
        self.data = data
        r = Reader(data)
        self.reader = r
        self.count = r.s32(0)
        self.records_at = r.u32(4)
        self.records = []
        if not (0 <= self.count <= 0x10000):
            raise Malformed(f"record count {self.count}")
        for i in range(self.count):
            self.records.append(Record(r, self.records_at + 0x68 * i))
        self.textures = texture_archive(data)

    def texture_by_name(self):
        by = {}
        for t in self.textures:
            by.setdefault(t.name.lower(), t)
        return by


# --- Archives ---------------------------------------------------------------------------------


def archive_members(data):
    """The members of a .mlk / .sml / .sst archive (battle_files.c): {s16; s16; s16
    count; s16}, then 0x10-byte entries {s32 key; u32 offset; u32 size; u32}. Returns
    [(key, bytes)]; raises Malformed for the few malformed archives on the disc."""
    if len(data) < 8:
        raise Malformed("archive shorter than its header")
    count = struct.unpack_from(">h", data, 4)[0]
    if count < 0 or 8 + 0x10 * count > len(data):
        raise Malformed(f"archive count {count}")
    out = []
    for i in range(count):
        key, offset, size = struct.unpack_from(">iII", data, 8 + 0x10 * i)
        if offset + size > len(data):
            raise Malformed(f"archive member {i} past the end")
        out.append((key, data[offset:offset + size]))
    return out


def mll_members(data):
    """The members of a .mll archive (archive_data.c): {s16 0; s16 -1; s16 count; s16 -1},
    0x20-byte directory records {char name[0x14]; u32 offset; u32 size; s32 -1}."""
    count = struct.unpack_from(">h", data, 4)[0]
    out = []
    for i in range(count):
        at = 8 + 0x20 * i
        name = data[at:at + 0x14].split(b"\0", 1)[0].decode("latin-1")
        offset, size = struct.unpack_from(">II", data, at + 0x14)
        out.append((name, data[offset:offset + size]))
    return out


def model_files(path, data):
    """Every model file in a disc file, as [(label, bytes)]: a .mld is one, a .mlk or
    .sml archive one per member, a .mll the members named .mld."""
    lower = path.lower()
    data = aklz(data)
    if lower.endswith((".mlk", ".sml")):
        return [(f"{key:08X}", member) for key, member in archive_members(data)]
    if lower.endswith(".mll"):
        return [(name, member) for name, member in mll_members(data) if name.lower().endswith(".mld")]
    return [("", data)]
