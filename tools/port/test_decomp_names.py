import tempfile
import unittest
from pathlib import Path
from unittest import mock

import decomp_names

SYMBOLS = """fn_80001000 = .text:0x80001000; // type:function size:0x10
lbl_80300000 = .data:0x80300000; // type:object size:0x4
lbl_80300004 = .data:0x80300004; // type:object size:0x4
"""
SOURCE = """/* fn_80001000 sets lbl_80300000; see src/matching/fn_80001000.c */
extern int lbl_80300000;
void fn_80001000(void) {
    lbl_80300000 = 1;
    use(lbl_80300000.c);
    report("fn_80001000 lbl_80300000");
    fn_80001000_inline();
}
"""
OTHER = "void f(int taken_name) { lbl_80300004 = taken_name; }\n"
CONFIG = '{"src/matching/fn_80001000.c": {"symbol": "fn_80001000"}}\n'


def table():
    return {"fn_80001000": "first_function", "lbl_80300000": "first_global", "lbl_80300004": "taken_name"}


class DecompNamesTest(unittest.TestCase):
    def tree(self, root: Path) -> None:
        (root / "config/GEAE8P").mkdir(parents=True)
        (root / "src/matching").mkdir(parents=True)
        (root / "config/GEAE8P/symbols.txt").write_text(SYMBOLS)
        (root / "config/GEAE8P/function_select_overrides.json").write_text(CONFIG)
        (root / "src/matching/fn_80001000.c").write_text(SOURCE)
        (root / "src/matching/other.c").write_text(OTHER)

    def test_apply_and_back(self):
        functions = {"80001000": "first_function"}
        data = {"80300000": {"name": "first_global"}, "80300004": {"name": "taken_name"}}
        with tempfile.TemporaryDirectory() as tmp, \
                mock.patch.object(decomp_names, "table", table), \
                mock.patch.object(decomp_names.port_names, "load", lambda: functions), \
                mock.patch.object(decomp_names.port_names, "load_data", lambda: data):
            root = Path(tmp) / "decomp"
            self.tree(root)
            self.assertEqual(decomp_names.run(root, write=True), 0)
            text = (root / "src/matching/fn_80001000.c").read_text()
            self.assertIn("void first_function(void)", text)
            self.assertIn("first_global = 1;", text)
            self.assertIn("use(first_global.c);", text)               # a member in code
            self.assertIn('"fn_80001000 lbl_80300000"', text)      # a literal keeps its bytes
            self.assertIn("src/matching/fn_80001000.c", text)       # a path keeps its name
            self.assertIn("fn_80001000_inline", text)               # another identifier
            symbols = (root / "config/GEAE8P/symbols.txt").read_text()
            self.assertIn("first_function = .text:0x80001000;", symbols)
            self.assertIn("lbl_80300004 = .data", symbols)          # refused: a parameter's name
            config = (root / "config/GEAE8P/function_select_overrides.json").read_text()
            self.assertIn('"src/matching/fn_80001000.c": {"symbol": "first_function"}', config)

            back = decomp_names.addressed(root, Path(tmp) / "cache")
            self.assertNotEqual(back, root.resolve())
            self.assertEqual((back / "src/matching/fn_80001000.c").read_text(), SOURCE)
            self.assertEqual((back / "src/matching/other.c").read_text(), OTHER)
            self.assertEqual((back / "config/GEAE8P/symbols.txt").read_text(), SYMBOLS)
            self.assertEqual((back / "config/GEAE8P/function_select_overrides.json").read_text(), CONFIG)

    def test_view_types(self):
        source = ("typedef struct Fn80001000Object { int a; } Fn80001000Object;\n"
                  "typedef struct State_80001000 { int a; } State_80001000;\n"
                  "typedef struct Fn80002000Object { int a; } Fn80002000Object;\n"
                  "/* Fn80001000Object */ char *s = \"Fn80001000Object\"; int FirstFunctionState;\n")
        import viewrename
        with mock.patch.object(viewrename, "names", {"80001000": "first_function"}):
            text, count = decomp_names.rename_views(source)
        self.assertEqual(count, 1)
        self.assertIn("} FirstFunctionObject;", text)
        self.assertIn("/* FirstFunctionObject */", text)             # a comment follows the code
        self.assertIn('"Fn80001000Object"', text)                    # a literal keeps its bytes
        self.assertIn("} State_80001000;", text)                     # its new name is taken
        self.assertIn("} Fn80002000Object;", text)                   # no named function there


if __name__ == "__main__":
    unittest.main()
