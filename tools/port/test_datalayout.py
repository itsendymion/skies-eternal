"""Tests for the retail data layouts (python3 -m unittest discover -s tools/port)."""

import unittest
from types import SimpleNamespace

import datalayout as d


class MergeTest(unittest.TestCase):
    def test_contiguous_scalars_join(self):
        self.assertEqual(d.merge([[0, 0, "w", 1, 4, 4], [4, 4, "w", 2, 4, 4]]), [[0, 0, "w", 3, 4, 4]])

    def test_struct_array_fields_become_strided_runs(self):
        # struct { int a; void *p; } x[3]: retail stride 8, host stride 16.
        ops = []
        for i in range(3):
            ops += [[8 * i, 16 * i, "w", 1, 4, 4], [8 * i + 4, 16 * i + 8, "p", 1, 4, 8]]
        self.assertEqual(d.merge(ops), [[0, 0, "w", 3, 8, 16], [4, 8, "p", 3, 8, 16]])

    def test_runs_that_do_not_continue_stay_apart(self):
        ops = [[0, 0, "w", 2, 4, 4], [12, 12, "w", 1, 4, 4]]
        self.assertEqual(d.merge(ops), ops)


class LayoutTest(unittest.TestCase):
    symbol = SimpleNamespace(size=24)

    def decl(self, ops, retail_size, host_size, element=False, record=False):
        return {"type": "T", "element": element, "retail_size": retail_size, "host_size": host_size,
                "host_align": 8, "ops": ops, "record": record, "error": None}

    def test_scalars_keep_retail_layout(self):
        layout = d.layout_for(self.symbol, [self.decl([[0, 0, "w", 6, 4, 4]], 24, 24)], None, None)
        self.assertTrue(layout["identity"])
        self.assertEqual(layout["ops"], [[0, 0, "w", 6, 4, 4]])

    def test_pointers_lay_out_on_their_own_and_the_tail_moves(self):
        # A pointer table of 2 declared over a 24-byte symbol: the 16 bytes after it
        # follow it on the host.
        layout = d.layout_for(self.symbol, [self.decl([[0, 0, "p", 2, 4, 8]], 8, 16)], "4byte", None)
        self.assertFalse(layout["identity"])
        self.assertEqual(layout["ops"], [[0, 0, "p", 2, 4, 8], [8, 16, "w", 4, 4, 4]])
        self.assertEqual(layout["host_size"], 32)

    def test_unknown_bound_array_covers_the_symbol(self):
        layout = d.layout_for(self.symbol, [self.decl([[0, 0, "h", 1, 2, 2]], 2, 2, element=True)], None, None)
        self.assertEqual(layout["ops"], [[0, 0, "h", 12, 2, 2]])

    def test_plain_bytes_take_the_annotation(self):
        symbol = SimpleNamespace(size=4)
        layout = d.layout_for(symbol, [self.decl([[0, 0, "b", 4, 1, 1]], 4, 4)], "4byte", None)
        self.assertEqual(layout["ops"], [[0, 0, "w", 1, 4, 4]])

    def test_a_structure_of_bytes_keeps_its_bytes(self):
        # A GXColor that CodeWarrior copies with one lwz, so symbols.txt says 4byte.
        symbol = SimpleNamespace(size=4)
        layout = d.layout_for(symbol, [self.decl([[0, 0, "b", 4, 1, 1]], 4, 4, record=True)], "4byte", None)
        self.assertEqual(layout["ops"], [[0, 0, "b", 4, 1, 1]])


class ImageTest(unittest.TestCase):
    def test_overflowing_declaration_swaps_an_undeclared_neighbour(self):
        symbols = {"a": SimpleNamespace(address=0x100, size=8, section=".data"),
                   "b": SimpleNamespace(address=0x108, size=8, section=".data")}
        layouts = {"a": {"identity": True, "ops": [[0, 0, "w", 2, 4, 4]], "unclipped": [[0, 0, "w", 4, 4, 4]]}}
        swaps = d.image_swaps(symbols, layouts, {}, 0x100, 0x110, [(0x100, 0x110)])
        self.assertEqual(swaps, [[0, "w", 4, 4]])


if __name__ == "__main__":
    unittest.main()
