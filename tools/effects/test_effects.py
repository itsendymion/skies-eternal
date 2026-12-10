"""Tests of tools/effects/effects.py on made-up tables (no disc data)."""

import random
import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import effects  # noqa: E402

COMMANDS, STAGE = effects.load_schema()


def by_name(name):
    return next(r for r in COMMANDS.values() if r["name"] == name)


def table(payloads, pad=b"\xAB\xCD\xEF\x01"):
    """A command table file from [(row, {field: value})], payloads 8-aligned with `pad`
    bytes in the gaps, as the disc's files are laid out."""
    count = len(payloads)
    entries_size = 0x10 * (count + 1)
    body = bytearray()
    entries = bytearray()
    for row, values in payloads:
        data = effects.payload_from(row, values)
        offset = entries_size + len(body)
        entries += struct.pack(">hhIiI", row["id"], row["group"], 0, len(data), offset)
        body += data
        while len(body) % 8:
            body += pad[:1]
            pad = pad[1:] + pad[:1]
    entries += struct.pack(">hhIiI", -1, -1, 0, 0, entries_size + len(body))
    header = struct.pack(">hhIII", count + 1, 4, 0, 0, len(entries) + len(body))
    return header + bytes(entries) + bytes(body)


class SchemaTest(unittest.TestCase):
    def test_schema_agrees_with_converter(self):
        self.assertEqual(effects.check(), [])

    def test_lua_names(self):
        self.assertEqual(effects.lua_name("MOT PLAY(FP)"), "mot_play_fp")
        self.assertEqual(effects.lua_name("PUTMODEL-"), "putmodel_minus")
        self.assertEqual(effects.lua_name("MOTION BIND+"), "motion_bind_plus")
        self.assertEqual(effects.lua_name("(SAMPLE)"), "sample")

    def test_check_catches_a_wrong_width(self):
        import json, tempfile
        schema = json.loads(effects.SCHEMA_PATH.read_text())
        row = next(r for r in schema["commands"] if r["name"] == "ALLHIT")
        start = next(f for f in row["fields"] if f["name"] == "start")
        start["type"] = "u32"
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
            json.dump(schema, f)
        errors = effects.check(f.name)
        self.assertTrue(any("ALLHIT" in e and "widths" in e for e in errors), errors)


    def test_check_refuses_a_lua_keyword(self):
        import json, tempfile
        schema = json.loads(effects.SCHEMA_PATH.read_text())
        row = next(r for r in schema["commands"] if r["name"] == "PUTMODEL")
        next(f for f in row["fields"] if f["name"] == "finish")["name"] = "end"
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
            json.dump(schema, f)
        self.assertTrue(any("'end'" in e for e in effects.check(f.name)))

    def test_schema_file_is_formatted(self):
        import json
        text = effects.SCHEMA_PATH.read_text()
        self.assertEqual(effects.format_schema(json.loads(text)), text)


class FloatTextTest(unittest.TestCase):
    def test_every_pattern_reads_back(self):
        rng = random.Random(7)
        patterns = [0, 0x80000000, 0x3F800000, 0x7F800000, 0xFF800000, 0x7FC00001, 1, 0x00800000]
        patterns += [rng.getrandbits(32) for _ in range(20000)]
        for bits in patterns:
            text = effects.f32_text(bits)
            self.assertEqual(effects.f32_from_text(text), bits, text)

    def test_short_forms(self):
        for value, text in [(90.0, "90.0"), (0.5, "0.5"), (-2.25, "-2.25"), (1e-5, "1e-05")]:
            bits = struct.unpack(">I", struct.pack(">f", value))[0]
            self.assertEqual(effects.f32_text(bits), text)


class CommandTableTest(unittest.TestCase):
    def setUp(self):
        allhit, se, putmodel = by_name("ALLHIT"), by_name("SE REQUEST"), by_name("PUTMODEL")
        self.data = table([
            (allhit, {"kind": 0x18, "sub": 7, "slot": 2, "start": 30, "rate": 1.5}),
            (se, {"kind": 0x18, "sub": 7, "start": 12, "sound": 40}),
            (putmodel, {"kind": 0x18, "sub": 8, "model": 1002001, "start": 4, "finish": 9,
                        "frame_table": [(0, 1), (3, 2)], "base": [0.0, 10.5, -3.25]}),
            (allhit, {"kind": 0x05, "sub": 99, "start": 1}),
            (allhit, {"kind": 0x05, "sub": 3, "start": 2}),
        ])

    def test_classify(self):
        self.assertEqual(effects.classify(self.data, "made-up0.std"), "resource")

    def test_parse_and_values(self):
        p = effects.parse_resource(self.data, COMMANDS)
        self.assertEqual(len(p["commands"]), 5)
        values = dict((f["name"], v) for f, v in p["commands"][0]["values"])
        self.assertEqual(values["start"], 30)
        self.assertEqual(effects.f32_text(values["rate"]), "1.5")
        values = dict((f["name"], v) for f, v in p["commands"][2]["values"])
        self.assertEqual(values["frame_table"][:3], [(0, 1), (3, 2), (0, 0)])

    def test_scenes_follow_the_match_rule(self):
        p = effects.parse_resource(self.data, COMMANDS)
        keys = [(k, s, len(cs)) for k, s, cs in effects.scenes(p)]
        # Kind 0x18 splits on the sub; kind 0x05 ignores it, so its two commands are one run.
        self.assertEqual(keys, [(0x18, 7, 2), (0x18, 8, 1), (0x05, None, 2)])

    def test_round_trip_reads(self):
        p = effects.parse_resource(self.data, COMMANDS)
        rebuilt = effects.rebuild_resource(p)
        self.assertTrue(effects.same_reads(p, rebuilt, self.data))
        # The pads are not read: the rebuild writes zeros there.
        self.assertNotEqual(rebuilt, self.data)
        self.assertEqual(len(effects.read_mask(p)) + len(p["uncovered"]), len(self.data))

    def test_a_changed_byte_is_seen(self):
        p = effects.parse_resource(self.data, COMMANDS)
        broken = bytearray(effects.rebuild_resource(p))
        broken[0x10 + p["commands"][1]["offset"] + 0x1A] ^= 1
        self.assertFalse(effects.same_reads(p, bytes(broken), self.data))

    def test_unknown_field_is_an_error(self):
        with self.assertRaises(KeyError):
            effects.payload_from(by_name("ALLHIT"), {"strat": 3})

    def test_dump_names_commands(self):
        import io
        out = io.StringIO()
        effects.dump_resource(effects.parse_resource(self.data, COMMANDS), out)
        text = out.getvalue()
        self.assertIn("scene { kind 0x18 sub 7 }", text)
        self.assertIn("se_request {", text)
        self.assertIn("rate = 1.5", text)


class StageBufferTest(unittest.TestCase):
    def test_round_trip(self):
        rotate, flip = STAGE[4], STAGE[8]
        payloads = [effects.payload_from(rotate, {"index": 1, "period_z": 120.0}),
                    effects.payload_from(flip, {"index": 2, "frame_count": 4})]
        records = struct.pack(">hhIII", 4, 0, 0, 0, 0) + struct.pack(">hhIII", 8, 0, 0, 0, 0)
        records += struct.pack(">hhIII", -1, -1, 0, 0, 0)
        board = bytes(range(81))
        entry = struct.pack(">I", 2) + records + payloads[0] + payloads[1] + board
        buf = effects.parse_stage_buffer(entry, STAGE, True)
        self.assertEqual([c["row"]["name"] for c in buf["commands"]], ["ROTATE", "UV_FLIPBOOK"])
        self.assertEqual(buf["tail"], board)


if __name__ == "__main__":
    unittest.main()
