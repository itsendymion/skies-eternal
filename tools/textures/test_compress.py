"""Tests for compress.py: the DDS header aurora reads, mip levels, and (when the encoder is
installed) a round trip through ASTC."""

import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compress  # noqa: E402

try:
    import numpy as np
except ImportError:  # pragma: no cover
    np = None
try:
    import astc_encoder  # noqa: F401
    from PIL import Image
except ImportError:  # pragma: no cover
    astc_encoder = None


class DdsHeader(unittest.TestCase):
    def test_header_reads_back(self):
        data = compress.dds_header("astc4x4", 512, 256, 10)
        self.assertEqual(len(data), 148)
        self.assertEqual(compress.read_dds(data + b"\0" * 16), ("astc4x4", 512, 256, 10, 148))

    def test_fields_aurora_checks(self):
        # aurora lib/gfx/dds_io.cpp: header size 124, pixel format size 32, the mip-count
        # flag and the complex and mipmap caps for more than one level, DX10 2D, array 1.
        data = compress.dds_header("astc8x8", 64, 64, 7)
        size, flags, height, width, linear, _depth, mips = struct.unpack_from("<7I", data, 4)
        self.assertEqual((size, height, width, mips), (124, 64, 64, 7))
        self.assertTrue(flags & compress.DDSD_MIPMAPCOUNT)
        self.assertEqual(linear, 8 * 8 * 16)  # 8 x 8 blocks of 16 bytes
        self.assertEqual(struct.unpack_from("<I", data, 76)[0], 32)
        caps = struct.unpack_from("<I", data, 108)[0]
        self.assertEqual(caps & 0x400008, 0x400008)
        self.assertEqual(struct.unpack_from("<5I", data, 128), (162, 3, 0, 1, 0))

    def test_dxgi_codes_match_aurora(self):
        # aurora lib/gfx/dds_io.cpp, resolve_dx10_format: "case 162: return ...ASTC8x8Unorm".
        source = os.path.join(os.path.dirname(__file__), "..", "..", "extern", "aurora", "lib", "gfx", "dds_io.cpp")
        if not os.path.exists(source):
            self.skipTest("needs the aurora submodule")
        with open(source) as f:
            text = f.read()
        import re
        cases = {int(code): name for code, name in re.findall(r"case (\d+):\s*return wgpu::TextureFormat::(\w+);", text)}
        expected = {"astc4x4": "ASTC4x4Unorm", "astc8x8": "ASTC8x8Unorm"}
        for fmt, spec in compress.FORMATS.items():
            self.assertEqual(cases.get(spec["dxgi"]), expected[fmt], fmt)

    def test_single_level_has_no_mip_flags(self):
        data = compress.dds_header("astc4x4", 16, 16, 1)
        _size, flags = struct.unpack_from("<2I", data, 4)
        self.assertFalse(flags & compress.DDSD_MIPMAPCOUNT)

    def test_block_bytes_round_up(self):
        self.assertEqual(compress.block_bytes("astc4x4", 2, 2), 16)
        self.assertEqual(compress.block_bytes("astc8x8", 16, 8), 32)
        self.assertEqual(compress.full_mip_count(512, 128), 10)

    def test_rejects_other_files(self):
        with self.assertRaises(ValueError):
            compress.read_dds(b"\x89PNG" + b"\0" * 200)

    def test_sidecars(self):
        self.assertTrue(compress.is_sidecar("tex1_8x8_00_14_mip1"))
        self.assertFalse(compress.is_sidecar("tex1_8x8_00_14"))

    def test_pick_format(self):
        self.assertEqual(compress.pick_format("astc8x8", 512, 512), "astc8x8")
        self.assertEqual(compress.pick_format("astc8x8", 12, 12), "astc4x4")
        self.assertIsNone(compress.pick_format("astc4x4", 6, 10))


@unittest.skipIf(np is None, "needs numpy")
class MipLevels(unittest.TestCase):
    def test_halves_down_to_one(self):
        rgba = np.zeros((8, 4, 4), np.uint8)
        sizes = [level.shape[:2] for level in compress.mip_chain(rgba, compress.full_mip_count(4, 8))]
        self.assertEqual(sizes, [(8, 4), (4, 2), (2, 1), (1, 1)])

    def test_transparent_texels_do_not_darken(self):
        rgba = np.zeros((2, 2, 4), np.uint8)
        rgba[0, 0] = (200, 100, 50, 255)  # one visible texel, three transparent black ones
        out = compress.next_level(rgba)
        self.assertEqual(out[0, 0].tolist(), [200, 100, 50, 64])

    def test_hidden_colour_survives(self):
        rgba = np.zeros((2, 2, 4), np.uint8)
        rgba[..., :3] = (10, 20, 30)
        self.assertEqual(compress.next_level(rgba)[0, 0].tolist(), [10, 20, 30, 0])


@unittest.skipIf(astc_encoder is None or np is None, "needs astc-encoder-py, pillow and numpy")
class RoundTrip(unittest.TestCase):
    def test_build_and_compare(self):
        with tempfile.TemporaryDirectory() as tmp:
            pack, out = os.path.join(tmp, "pack"), os.path.join(tmp, "out")
            os.makedirs(os.path.join(pack, "sub"))
            y, x = np.mgrid[0:64, 0:32]
            image = np.dstack([x * 8, y * 4, (x + y) % 256, np.full_like(x, 255)]).astype(np.uint8)
            Image.fromarray(image, "RGBA").save(os.path.join(pack, "sub", "tex1_8x16_00000000000000aa_14.png"))
            Image.fromarray(image[:10, :6], "RGBA").save(os.path.join(pack, "tex1_2x3_00000000000000bb_14.png"))
            self.assertEqual(compress.main(["build", pack, "-o", out, "--jobs", "1"]), 0)
            dds = os.path.join(out, "sub", "tex1_8x16_00000000000000aa_14.dds")
            with open(dds, "rb") as f:
                data = f.read()
            fmt, w, h, mips, offset = compress.read_dds(data)
            self.assertEqual((fmt, w, h, mips), ("astc4x4", 32, 64, 7))
            expected = sum(compress.block_bytes(fmt, lw, lh) for lw, lh in compress.level_sizes(w, h, mips))
            self.assertEqual(len(data) - offset, expected)
            self.assertGreater(compress.psnr(image, compress.decode_dds(dds)), 35)
            # Not a whole number of 4x4 blocks: kept as the PNG.
            self.assertTrue(os.path.exists(os.path.join(out, "tex1_2x3_00000000000000bb_14.png")))
            # Listed with --single-level: a rerun converts it again, to its top level alone.
            listing = os.path.join(tmp, "single.txt")
            with open(listing, "w") as f:
                f.write("# lettering\ntex1_8x16_00000000000000aa_14.png\n")
            self.assertEqual(compress.main(["build", pack, "-o", out, "--jobs", "1", "--single-level", listing]), 0)
            with open(dds, "rb") as f:
                self.assertEqual(compress.read_dds(f.read())[3], 1)


class SingleLevel(unittest.TestCase):
    def test_reads_a_list_and_a_manifest(self):
        with tempfile.TemporaryDirectory() as tmp:
            listing, manifest = os.path.join(tmp, "list.txt"), os.path.join(tmp, "manifest.json")
            with open(listing, "w") as f:
                f.write("# comment\ntex1_a.png  # the commands\n\ntex1_b.png\n")
            with open(manifest, "w") as f:
                f.write('{"files": [{"name": "x", "path": "/redraws/tex1_c.png"}]}')
            self.assertEqual(compress._single_level(listing), {"tex1_a.png", "tex1_b.png"})
            self.assertEqual(compress._single_level(manifest), {"tex1_c.png"})
            self.assertEqual(compress._single_level(None), set())


if __name__ == "__main__":
    unittest.main()
