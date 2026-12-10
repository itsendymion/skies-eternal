import json
import tempfile
import unittest
from pathlib import Path

import names


class Names(unittest.TestCase):
    def test_token(self):
        self.assertEqual(names.TOKEN_RE.findall("fn_800E88FC(1); src/matching/fn_800E88FC.c fn_800E88FC_inline "
                                                "skies_fn_800E88FC (void *)fn_80005600"),
                         ["800E88FC", "80005600"])

    def test_label_token(self):
        self.assertEqual(names.LABEL_RE.findall("lbl_8030CEA0.flags; &lbl_80347450[2]; lbl_8030CEA0_view "
                                                "my_lbl_8030CEA0 lbl_8030cea0 (u8 *)lbl_802B141C lbl_80311970.c & 0xFFFF"),
                         ["8030CEA0", "80347450", "802B141C", "80311970"])

    def test_table_problems(self):
        defined = {"80005600": None, "80005954": None}
        self.assertEqual(names.table_problems({"80005600": "heap_check"}, defined), [])
        problems = names.table_problems({"80005600": "heap_check", "80005954": "heap_check",
                                         "80005968": "heap_create"}, defined)
        self.assertEqual(len(problems), 2)
        self.assertTrue(names.table_problems({"80005600": "check"}, defined))
        self.assertTrue(names.table_problems({"80005600": "fn_check_it"}, defined))


class RetailDataTest(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        path = Path(self.folder.name) / "symbols.txt"
        path.write_text("lbl_80314B80 = .bss:0x80314B80; // type:object size:0x400\n"
                        "lbl_802B141C = .rodata:0x802B141C; // type:object size:0xE data:string\n"
                        "fn_80005600 = .text:0x80005600; // type:function size:0x354\n"
                        "sound_state = .sbss:0x80347000; // type:object size:0x8\n", encoding="utf-8")
        self.retail = names.RetailData(path)

    def tearDown(self):
        self.folder.cleanup()

    def test_known(self):
        self.assertTrue(self.retail.known("80314B80"))   # a symbol of its own
        self.assertTrue(self.retail.known("80314E50"))   # a piece inside it
        self.assertTrue(self.retail.known("802B141C"))
        self.assertTrue(self.retail.known("80347004"))   # inside a named object
        self.assertFalse(self.retail.known("80347000"))  # the named object's own start is not a label
        self.assertFalse(self.retail.known("80005600"))  # code
        self.assertFalse(self.retail.known("80314F80"))  # past the end

    def entry(self, name, what="the sound manager's state", evidence="audio_system.c's comment"):
        return {"name": name, "what": what, "evidence": evidence}

    def test_data_problems(self):
        self.assertEqual(names.data_problems({"80314B80": self.entry("sound_manager_state")}, {}, self.retail), [])
        self.assertEqual(len(names.data_problems({"80005600": self.entry("heap_thing")}, {}, self.retail)), 1)
        self.assertEqual(len(names.data_problems({"80314B80": self.entry("sound")}, {}, self.retail)), 1)
        self.assertEqual(len(names.data_problems({"80314B80": self.entry("lbl_state")}, {}, self.retail)), 1)
        # Nothing is named without saying what it is and why.
        self.assertEqual(len(names.data_problems({"80314B80": self.entry("sound_state", evidence=" ")}, {},
                                                 self.retail)), 1)
        # A global's name is not a function's.
        self.assertEqual(len(names.data_problems({"80314B80": self.entry("heap_check")}, {"80005600": "heap_check"},
                                                 self.retail)), 1)
        both = {"80314B80": self.entry("sound_state_pair"), "802B141C": self.entry("sound_state_pair")}
        self.assertEqual(len(names.data_problems(both, {}, self.retail)), 1)


class TranslateTest(unittest.TestCase):
    def setUp(self):
        self.saved = names._TABLES
        functions = {"heap_check": "fn_80005600"}
        data = {"field_script_state": "lbl_8030CEA0", "actor_list_head": "lbl_80347450"}
        names._TABLES = {"labels": data, "back": {**functions, **data},
                         "names": {retail: name for name, retail in {**functions, **data}.items()}}

    def tearDown(self):
        names._TABLES = self.saved

    def test_label(self):
        self.assertEqual(names.label("field_script_state"), "lbl_8030CEA0")
        self.assertEqual(names.label("lbl_8030CEA0"), "lbl_8030CEA0")
        self.assertEqual(names.label("heap_check"), "heap_check")  # functions are not data
        self.assertEqual(names.label("Fn80179554State"), "Fn80179554State")

    def test_to_addresses(self):
        self.assertEqual(names.to_addresses("call heap_check(ptr @field_script_state) @heap_check_inner "
                                            "movq actor_list_head@GOTPCREL(%rip), %rax"),
                         "call fn_80005600(ptr @lbl_8030CEA0) @heap_check_inner "
                         "movq lbl_80347450@GOTPCREL(%rip), %rax")

    def test_to_names(self):
        self.assertEqual(names.to_names("lbl_8030CEA0 (.bss 0x8030CEA0): read by fn_80005600 and fn_80005954, "
                                        "lbl_80347450[1], lbl_80300000"),
                         "field_script_state (.bss 0x8030CEA0): read by heap_check and fn_80005954, "
                         "actor_list_head[1], lbl_80300000")

    def test_data_pattern(self):
        import re
        pattern = re.compile(r"\b%s\b" % names.data_pattern())
        self.assertEqual(pattern.findall("extern u8 lbl_802B141C[]; extern Global field_script_state; "
                                         "heap_check(); actor_list_head_count"),
                         ["lbl_802B141C", "field_script_state"])


class RenderTest(unittest.TestCase):
    def test_render_orders_and_fills(self):
        text = names.render({"80005954": "heap_destroy", "80005600": "heap_check"},
                            {"80347450": {"name": "actor_list_head", "what": "w", "evidence": "e"},
                             "8030CEA0": {"evidence": "e", "name": "field_script_state", "what": "w"}})
        table = json.loads(text)
        self.assertEqual(list(table["names"]), ["80005600", "80005954"])
        self.assertEqual(list(table["data"]), ["8030CEA0", "80347450"])
        self.assertEqual(list(table["data"]["8030CEA0"]), ["name", "what", "evidence"])


class LinkgenTest(unittest.TestCase):
    def test_by_label_and_render_names(self):
        import linkgen
        saved = names._TABLES
        names._TABLES = {"labels": {"field_script_state": "lbl_8030CEA0"},
                         "back": {"field_script_state": "lbl_8030CEA0"},
                         "names": {"lbl_8030CEA0": "field_script_state"}}
        try:
            port: dict[str, str] = {}
            self.assertEqual(linkgen.by_label({"field_script_state", "lbl_80300000", "heap_check"}, port),
                             {"lbl_8030CEA0", "lbl_80300000", "heap_check"})
            self.assertEqual(port, {"lbl_8030CEA0": "field_script_state"})
            layout = object.__new__(linkgen.Layout)
            layout.aliases = {"lbl_8030CEA0": 0x10, "lbl_80300000": 0x20}
            layout.own = {"lbl_8030CEA0": {"host_size": 8}}
            layout.placeholders = {"lbl_8030CEA0": 16}
            layout.table = [("lbl_8030CEA0", 0x8030CEA0, 4, 8, [], True, False)]
            renamed = layout.renamed(port)
            self.assertEqual(renamed.aliases, {"field_script_state": 0x10, "lbl_80300000": 0x20})
            self.assertEqual(list(renamed.own), ["field_script_state"])
            self.assertEqual(list(renamed.placeholders), ["field_script_state"])
            self.assertEqual(renamed.table[0][0], "field_script_state")
            self.assertEqual(layout.table[0][0], "lbl_8030CEA0")
        finally:
            names._TABLES = saved


if __name__ == "__main__":
    unittest.main()
