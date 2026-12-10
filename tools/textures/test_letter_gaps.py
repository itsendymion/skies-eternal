"""Tests for letter_gaps.py: letters a redraw runs together, brings too close, breaks or bites
into are flagged; a redraw that keeps the original's gaps is not."""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import letter_gaps  # noqa: E402

try:
    import numpy as np
    import scipy  # noqa: F401
except ImportError:  # pragma: no cover
    np = None


def word(*boxes, h=12, w=24):
    """A 1x coverage of solid rectangles (x0, y0, x1, y1 in texels)."""
    a = np.zeros((h, w), np.float32)
    for x0, y0, x1, y1 in boxes:
        a[y0:y1, x0:x1] = 1
    return a


def up(a, s=4):
    return np.kron(a, np.ones((s, s), np.float32))


def kinds(res):
    return sorted(f["kind"] for f in res["flags"])


@unittest.skipIf(np is None, "needs numpy and scipy")
class Analyse(unittest.TestCase):
    def setUp(self):
        # two stems two texels apart
        self.orig = word((2, 2, 5, 10), (7, 2, 10, 10))

    def test_a_faithful_redraw_is_clean(self):
        res = letter_gaps.analyse(self.orig, up(self.orig), "ll")
        self.assertEqual(res["flags"], [])
        self.assertEqual((res["pieces_original"], res["pieces_redraw"], res["pieces_text"]), (2, 2, 2))

    def test_letters_joined_by_a_bar_touch(self):
        red = up(self.orig)
        red[8:12, 20:28] = 1  # an arm from one stem reaching the other, at the top
        res = letter_gaps.analyse(self.orig, red, "ll")
        self.assertIn("touching", kinds(res))
        self.assertIn("count", kinds(res))

    def test_a_faint_bridge_touches(self):
        red = up(self.orig)
        red[20:24, 20:28] = 0.3  # under half coverage: separate pieces, but the gap smears shut
        self.assertIn("touching", kinds(letter_gaps.analyse(self.orig, red)))

    def test_letters_drawn_too_close(self):
        red = up(self.orig)
        red[8:40, 20:25] = 1  # the left stem widened to within 3 pixels (3/4 texel) of the right one
        self.assertEqual(kinds(letter_gaps.analyse(self.orig, red)), ["close"])

    def test_letters_the_original_joins_are_left_alone(self):
        joined = word((2, 2, 5, 10), (7, 2, 10, 10), (5, 2, 7, 4))  # one piece by design
        self.assertEqual(letter_gaps.analyse(joined, up(joined))["flags"], [])

    def test_a_lost_stroke_breaks_a_letter(self):
        bar = word((2, 4, 16, 7))
        red = up(bar)
        red[:, 32:40] = 0
        self.assertIn("broken", kinds(letter_gaps.analyse(bar, red)))

    def test_a_bite_inside_a_solid_letter_is_a_notch(self):
        block = word((2, 2, 10, 10))
        red = up(block)
        red[20:26, 18:24] = 0
        self.assertEqual(kinds(letter_gaps.analyse(block, red)), ["notch"])

    def test_a_counter_a_little_larger_than_the_originals_is_no_notch(self):
        # a light redraw of a bold letter: its round counter reaches a pixel or two past the
        # original's into what is solid there, and closing smooths the steps of that edge
        orig = word((1, 1, 15, 15), h=16, w=16)
        y, x = np.mgrid[0:16, 0:16] + 0.5
        orig[(y - 8) ** 2 + (x - 8) ** 2 < 1.6 ** 2] = 0
        red = up(orig)
        y, x = np.mgrid[0:64, 0:64] + 0.5
        red[(y - 32) ** 2 + (x - 32) ** 2 < 11.5 ** 2] = 0
        self.assertEqual(letter_gaps.analyse(orig, red)["flags"], [])

    def test_expected_pieces(self):
        self.assertEqual(letter_gaps.expected_pieces("Rik'talish"), 12)
        self.assertEqual(letter_gaps.expected_pieces("Shock Troop"), 10)


if __name__ == "__main__":
    unittest.main()
