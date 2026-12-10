"""Tests for text_redraw.py's batch helpers: pack never writes the base pack, and cells keep
each sprite's ink inside its rectangle."""

import argparse
import json
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import text_redraw  # noqa: E402

try:
    import numpy as np
    import scipy  # noqa: F401
except ImportError:  # pragma: no cover
    np = None


class Pack(unittest.TestCase):
    def test_links_the_base_and_replaces_without_writing_it(self):
        with tempfile.TemporaryDirectory() as d:
            base, out, redraws = (os.path.join(d, n) for n in ("base", "new", "out"))
            os.makedirs(base)
            os.makedirs(redraws)
            for name, text in (("tex1_8x8_a_5.png", "base a"), ("tex1_8x8_b_5.png", "base b")):
                with open(os.path.join(base, name), "w") as f:
                    f.write(text)
            for name in ("tex1_8x8_a_5.png", "tex1_8x8_c_5.png"):
                with open(os.path.join(redraws, name), "w") as f:
                    f.write("redraw")
            recipes = os.path.join(d, "recipes.json")
            with open(recipes, "w") as f:
                json.dump({"textures": [{"name": n, "lookup": f"tex1_8x8_{n}_5.png", "parts": [{"box": [0, 0, 8, 8]}]}
                                        for n in ("a", "c")]}, f)
            text_redraw.command_pack(argparse.Namespace(recipes=recipes, redraws=redraws, base=base, output=out))
            with open(os.path.join(base, "tex1_8x8_a_5.png")) as f:
                self.assertEqual(f.read(), "base a")
            with open(os.path.join(out, "tex1_8x8_a_5.png")) as f:
                self.assertEqual(f.read(), "redraw")
            self.assertTrue(os.path.samefile(os.path.join(base, "tex1_8x8_b_5.png"), os.path.join(out, "tex1_8x8_b_5.png")))
            with open(os.path.join(out, "manifest.json")) as f:
                files = {e["lookup"]: e["replaces_base"] for e in json.load(f)["files"]}
            self.assertEqual(files, {"tex1_8x8_a_5.png": True, "tex1_8x8_c_5.png": False})


@unittest.skipIf(np is None, "needs numpy and scipy")
class Cells(unittest.TestCase):
    def test_ink_stays_with_its_cell(self):
        s = text_redraw.SCALE
        cov = np.zeros((4, 8), np.float32)
        cov[1:3, 1:3] = 1  # the left sprite's mark
        cov[1:3, 4:7] = 1  # the right sprite's, hard against the edge between them
        region = np.zeros((4 * s, 8 * s, 4), np.float32)
        region[..., 3] = 1  # ink everywhere, as an outline grown across the edge would leave
        kept = text_redraw._keep_to_cells(region, cov, (0, 0, 8, 4), [[0, 0, 4, 4], [4, 0, 8, 4]])
        # the left cell's pixels nearest the right mark (just left of x = 4) are cleared,
        # those by its own mark kept, and the right cell keeps its own
        self.assertEqual(kept[2 * s, 4 * s - 1, 3], 0)
        self.assertEqual(kept[2 * s, 2 * s, 3], 1)
        self.assertEqual(kept[2 * s, 5 * s, 3], 1)



try:
    import cv2  # noqa: F401
    import skimage  # noqa: F401
    from PIL import Image
except ImportError:  # pragma: no cover
    cv2 = None


@unittest.skipIf(np is None or cv2 is None, "needs numpy, scipy, opencv, scikit-image and pillow")
class BilinearBase(unittest.TestCase):
    def test_edge_into_a_gap_fades_as_at_1x(self):
        s = text_redraw.SCALE
        with tempfile.TemporaryDirectory() as d:
            os.makedirs(os.path.join(d, "orig"))
            tex = np.zeros((8, 8, 4), np.uint8)
            tex[:, 4:] = (200, 180, 120, 255)  # a panel strip, transparent gap to its left
            tex[1:3, 5:7, :3] = 20  # a dark mark, laid in as pixels
            name = "tex1_8x8_00000000000000aa_5.png"
            Image.fromarray(tex, "RGBA").save(os.path.join(d, "orig", name))
            entry = {"lookup": name, "base": "bilinear", "mask": "dark", "parts": [{"box": [5, 1, 7, 3], "pixels": True}]}
            text_redraw.redraw_texture(entry, d, os.path.join(d, "orig"), None, d)
            out = np.asarray(Image.open(os.path.join(d, name)).convert("RGBA"))
            # the gap's last texel fades in over its right half, as 1x bilinear does: 4x pixel
            # 3s+k samples the original at (3s+k+0.5)/s-0.5 (bicubic would undershoot here)
            row = out[6 * s, 3 * s:5 * s, 3].astype(int)
            for k in range(2 * s):
                u = (3 * s + k + 0.5) / s - 0.5
                self.assertLessEqual(abs(row[k] - 255 * min(max(u - 3, 0), 1)), 1, (k, row))
            # the part keeps its texels
            self.assertEqual(out[1 * s + 1, 5 * s + 1, 0], 20)


if __name__ == "__main__":
    unittest.main()
