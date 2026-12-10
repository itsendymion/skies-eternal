"""Tests for font.py on a tiny synthetic FontData.US: the run-length expansion, the I4 tile
order, the ASCII pairs, and a strip cut back into textures under their pack names."""

import argparse
import json
import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import font  # noqa: E402
import pack  # noqa: E402

try:
    import numpy as np
    from PIL import Image
except ImportError:  # pragma: no cover
    np = None


def make_font(glyph_tables):
    """AFNT, tables offset at +8, count at +0xC; each table (glyphs offset, count); each
    glyph (RLE flag, 0, bitmap offset). glyph_tables: lists of (rle, bytes)."""
    head = bytearray(b"AFNT" + bytes(4) + struct.pack(">II", 16, len(glyph_tables)))
    records_at = 16 + 8 * len(glyph_tables)
    records = sum(len(t) for t in glyph_tables) * 8
    data_at = records_at + records
    tables, recs, blobs = bytearray(), bytearray(), bytearray()
    for t in glyph_tables:
        tables += struct.pack(">II", records_at + len(recs), len(t))
        for rle, blob in t:
            recs += struct.pack(">HHI", 1 if rle else 0, 0, data_at + len(blobs))
            blobs += blob
    return bytes(head + tables + recs + blobs)


def solid(value):
    return bytes([value]) * font.BITMAP


class Expand(unittest.TestCase):
    def test_runs_fill_the_bitmap(self):
        data = bytes([0x11, 0x100 - 1, 0x22, 0x21])  # 255 + 33 = 288 = 0x120
        out = font.expand(data, 0)
        self.assertEqual(out, bytes([0x11]) * 255 + bytes([0x22]) * 33)


class DecodeI4(unittest.TestCase):
    def test_tiles_and_nibbles(self):
        texels = bytearray(font.BITMAP)
        texels[0] = 0xF0  # tile (0,0), row 0: texel 0 = 15, texel 1 = 0
        texels[32] = 0x0F  # tile (1,0) starts 32 bytes in: its row 0, texel 1 = x 9
        texels[3 * 32 + 4] = 0x80  # tile (0,1), row 1, texel 0 = (0, 9)
        img = font.decode_i4(bytes(texels))
        self.assertEqual(img[0][0], 255)
        self.assertEqual(img[0][1], 0)
        self.assertEqual(img[0][9], 255)
        self.assertEqual(img[9][0], 8 * 17)


class Glyphs(unittest.TestCase):
    def test_tables_rle_and_names(self):
        rle = bytes([0x77, 0x90, 0x77, 0x90])  # 144 + 144
        data = make_font([[(False, solid(0x12)), (True, rle)], [(False, solid(0))]])
        got = list(font.glyphs(data))
        self.assertEqual([(t, i, f) for t, i, f, _ in got], [(0, 0, False), (0, 1, True), (1, 0, False)])
        self.assertEqual(got[1][3], solid(0x77))
        self.assertEqual(font.name_of(got[0][3]), pack.lookup_name(0, 24, 24, pack.xxh64(solid(0x12))))
        self.assertTrue(font.name_of(got[0][3]).startswith("tex1_24x24_"))

    def test_magic(self):
        with self.assertRaises(ValueError):
            list(font.glyphs(b"NOPE" + bytes(12)))

    def test_ascii_pairs(self):
        self.assertEqual(font.chars_of(0, 0), " !")
        self.assertEqual(font.chars_of(0, (ord("V") - 0x20) // 2), "VW")
        self.assertIsNone(font.chars_of(1, 3))


class Codes(unittest.TestCase):
    def test_english_text_only(self):
        data = (b"\x00\x1d\\h(\x81sVyse\x81t)Hey\x7fFina.\\e\x00"  # a field script message
                b"\x00I\x81c I'm speechless. For now\x00"  # an item text with an ellipsis
                b"\x00\\h(\x81s\x82\xa0\x82\xa2\x82\xa4\x81t)\x82\xa6\x82\xa8\\e\x00"  # a Japanese test line
                b"AFKi\x81sAFKiAFKi\x81t\x00")  # model data that looks like text
        found = [codes for _, codes in font.text_codes(data)]
        self.assertEqual(found, [[0x8173, 0x8174], [0x8163]])

    def test_lookup_through_the_dol_tables(self):
        dol = bytearray(0x100 + 0x60)
        struct.pack_into(">I", dol, 0x1C, 0x100)  # data section 0: file offset,
        struct.pack_into(">I", dol, 0x48 + 0x1C, font.RANGES)  # address,
        struct.pack_into(">I", dol, 0x90 + 0x1C, 0x60)  # size
        struct.pack_into(">4H", dol, 0x100, 0x8140, 0x81AB, 1, 0)
        struct.pack_into(">4H", dol, 0x108, 0x824F, 0x82F1, 1, 0xCF)
        struct.pack_into(">2H", dol, 0x120, 0x845A, 0x25A)  # the special list, 0x20 on
        find = font.glyph_lookup(bytes(dol))
        self.assertEqual(find(0x8173), (1, 51))
        self.assertEqual(find(0x8250), (1, 0xD0))
        self.assertEqual(find(0x845A), (1, 0x25A))
        self.assertIsNone(find(0x889F))


@unittest.skipIf(np is None, "needs numpy and pillow")
class StripSplit(unittest.TestCase):
    def test_round_trip(self):
        with tempfile.TemporaryDirectory() as d:
            table0 = [(False, solid((k % 16) * 0x11)) for k in range(48)]
            path = os.path.join(d, "FontData.US")
            with open(path, "wb") as f:
                f.write(make_font([table0, [(False, solid(0xAA))]]))
            strip = os.path.join(d, "strip.png")
            font.main(["strip", path, "--chars", "Vyse 1", "--glyphs", "1:0", "-o", strip])
            with open(os.path.join(d, "strip.json")) as f:
                spec = json.load(f)
            # "1" (pair 8), "V" (27), "e" (34), "s"/"y" (41, 44), then table 1's glyph; no space
            self.assertEqual([(s["table"], s["index"]) for s in spec["slots"]],
                             [(0, 8), (0, 27), (0, 34), (0, 41), (0, 44), (1, 0)])
            self.assertEqual(spec["slots"][1]["chars"], "VW")
            self.assertEqual(spec["slots"][1]["cells"], [[24, 0, 36, 24], [36, 0, 48, 24]])
            self.assertEqual(spec["slots"][5]["cells"], [[120, 0, 144, 24]])
            img = np.asarray(Image.open(strip))
            self.assertEqual(img.shape, (24, 144, 4))
            # pair 27 is solid 27 % 16 = 11 per nibble: I = 11 * 17 in all four channels
            self.assertEqual(tuple(img[5, 30]), (187,) * 4)
            # a 2x "redraw": the strip scaled up, then cut back under the pack names
            big = os.path.join(d, "big.png")
            Image.fromarray(img).resize((288, 48), Image.NEAREST).save(big)
            font.main(["split", big, "--map", os.path.join(d, "strip.json"), "-o", os.path.join(d, "out")])
            for s in spec["slots"]:
                out = np.asarray(Image.open(os.path.join(d, "out", s["name"])))
                self.assertEqual(out.shape, (48, 48, 4))
                self.assertTrue((out[..., 0] == out[..., 3]).all())
            v = np.asarray(Image.open(os.path.join(d, "out", spec["slots"][1]["name"])))
            self.assertEqual(int(v[10, 10, 3]), 187)


if __name__ == "__main__":
    unittest.main()
