"""Tests for the function trace wrappers (tools/coverage/wrap.py, src/devtools/coverage.c).

A fixture source with the shapes the game's sources use is wrapped, compiled with the
runtime and run: the coverage file, the --trace-fn log and --knock-out must come out
as documented. The game's own sources must keep their line counts when wrapped.
Needs clang.

    python3 -m unittest discover -s tools/coverage -p "test_*.py"
"""

from __future__ import annotations

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import wrap  # noqa: E402

FIXTURE = r'''
typedef struct Pair { int a; int b; } Pair;
#define ATTRIBUTE_MACRO
#define DEFINE_GETTER(name, value) int name(void) { return value; }

int helper_count;

/* --- 0x80001000: adds --- */
static int add(int left, int right) { return left + right; }

/* --- 0x80001020: recursion through its own name --- */
int factorial(int n)
{
    return n <= 1 ? 1 : n * factorial(n - 1);
}

DEFINE_GETTER(get_seven, 7)
/* --- 0x80001040: a void with an attribute macro in front --- */
ATTRIBUTE_MACRO void bump(int *counter, /* a comment in the header */
                          int by) {
    *counter += by; /* { braces in a comment } */
    helper_count += add(by, 0);
}

/* --- 0x80001060: a struct by value --- */
Pair make_pair(int a, float scale, const char *label, void (*callback)(int), int table[4]) {
    Pair p;
    (void)label; (void)callback; (void)table;
    p.a = a;
    p.b = (int)(a * scale);
    return p;
}

int fn_80001080(int value) { return value * 2; }

int sum(int count, ...) { return count; }

int main(void) {
    int counter = 0;
    int table[4] = {1, 2, 3, 4};
    Pair p;
    skies_fn_frame = 5;
    bump(&counter, 3);
    skies_fn_frame = 6;
    bump(&counter, 4);
    p = make_pair(10, 1.5f, "x", 0, table);
    return (counter + factorial(4) + p.b + get_seven() + fn_80001080(1) + sum(1)) & 0xFF;
}
'''

RUNTIME_STUBS = r'''
#include <stdarg.h>
#include <stdio.h>
#include "platform.h"
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    va_list args; (void)level; (void)module;
    va_start(args, format); vfprintf(stderr, format, args); fputc('\n', stderr); va_end(args);
}
unsigned int skies_guest_address_lookup(const void *host) { (void)host; return 0; }
'''

MAIN_HOOK = r'''
int skies_fn_trace_configure(const char *, const char *, const char *, const char *, const char *, const char *);
int skies_trace_coverage_open(const char *);
void skies_coverage_write(void);
int fixture_main(void);
int main(int argc, char **argv) {
    int result;
    skies_trace_coverage_open(argv[1]);
    if (!skies_fn_trace_configure(argc > 3 && argv[3][0] ? argv[3] : 0, argv[2], 0, "8", 0, argc > 4 ? argv[4] : 0)) return 99;
    result = fixture_main();
    skies_coverage_write();
    return result;
}
'''


@unittest.skipUnless(shutil.which("clang"), "needs clang")
class WrapFixture(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.dir = Path(tempfile.mkdtemp())
        source = cls.dir / "fixture.c"
        source.write_text(FIXTURE.replace("int main(void)", "int fixture_main(void)"))
        (cls.dir / "stubs.c").write_text(RUNTIME_STUBS)
        (cls.dir / "hook.c").write_text(MAIN_HOOK)
        subprocess.run([sys.executable, str(ROOT / "tools/coverage/wrap.py"), str(source), str(cls.dir / "wrapped.c")],
                       check=True)
        cls.binary = cls.dir / "fixture"
        subprocess.run(["clang", "-std=gnu99", "-w", "-Werror=implicit-function-declaration", "-o", str(cls.binary),
                        "-include", str(ROOT / "src/prelude/skies_fn_trace.h"), "-I", str(ROOT / "src/host"),
                        str(cls.dir / "wrapped.c"), str(ROOT / "src/devtools/coverage.c"), str(cls.dir / "stubs.c"),
                        str(cls.dir / "hook.c")], check=True)

    @classmethod
    def tearDownClass(cls) -> None:
        shutil.rmtree(cls.dir)

    def run_fixture(self, trace: str = "", knock: str | None = None) -> tuple[int, dict[str, list[str]], str]:
        coverage = self.dir / "coverage.txt"
        log = self.dir / "trace.txt"
        args = [str(self.binary), str(coverage), str(log), trace] + ([knock] if knock is not None else [])
        result = subprocess.run(args, capture_output=True, text=True)
        rows = {}
        for line in coverage.read_text().splitlines():
            if not line.startswith("#"):
                fields = line.split("\t")
                rows[fields[0]] = fields
        return result.returncode, rows, log.read_text() if log.exists() else ""

    def test_line_count_kept(self) -> None:
        text = (self.dir / "fixture.c").read_text()
        wrapped = (self.dir / "wrapped.c").read_text()
        self.assertEqual(text.count("\n") + 1, wrapped.count("\n"))

    def test_skips_only_the_variadic(self) -> None:
        _, functions = wrap.transform((self.dir / "fixture.c").read_text(), "fixture.c")
        skipped = {f.name: f.skip for f in functions if f.skip}
        self.assertEqual(skipped, {"sum": "variadic"})

    def test_coverage(self) -> None:
        status, rows, _ = self.run_fixture()
        self.assertEqual(status, (7 + 24 + 15 + 7 + 2 + 1) & 0xFF)
        name, address, source, calls, first, last, callers = rows["bump"]
        self.assertEqual((address, calls, first, last, callers), ("0x80001040", "2", "5", "6", "fixture_main"))
        self.assertEqual(rows["add"][6], "bump")
        self.assertEqual(rows["factorial"][3], "4")
        self.assertEqual(rows["factorial"][6], "fixture_main,factorial")
        self.assertEqual(rows["fn_80001080"][1], "0x80001080")
        self.assertEqual(rows["make_pair"][1], "0x80001060")
        self.assertEqual(rows["fixture_main"][6], "(host)")
        self.assertNotIn("sum", rows)

    def test_trace(self) -> None:
        _, _, log = self.run_fixture("bump,0x80001060,add")
        lines = [line for line in log.splitlines() if not line.startswith("#")]
        self.assertEqual(lines[0], "5 > bump(counter=host:" + lines[0].split("host:")[1].split(",")[0] + ", by=3) from fixture_main")
        self.assertTrue(lines[1].startswith("5     counter@ 00 00 00 00"))
        self.assertEqual(lines[2], "5   > add(left=3, right=0) from bump")
        self.assertEqual(lines[3], "5   < add = 3")
        self.assertEqual(lines[4], "5 < bump")
        self.assertTrue(lines[5].startswith("5     counter@after 03 00 00 00"))
        self.assertIn("> make_pair(a=10, scale=1.5, label=host:", log)
        self.assertIn("< make_pair = {8 bytes: 0a 00 00 00 0f 00 00 00}", log)

    def test_knock_out(self) -> None:
        status, rows, _ = self.run_fixture("", "bump,fn_80001080=5")
        # bump never adds; fn_80001080 returns 5; add is never reached.
        self.assertEqual(status, (0 + 24 + 15 + 7 + 5 + 1) & 0xFF)
        self.assertEqual(rows["bump"][3], "2")
        self.assertNotIn("add", rows)


class GameSources(unittest.TestCase):
    def test_line_counts_and_skips(self) -> None:
        skipped = []
        for path in sorted((ROOT / "src").glob("*/**/*.c")):
            relative = path.relative_to(ROOT).as_posix()
            if not relative.startswith(("src/game/", "src/engine/", "src/musyx/")) or "/vendor/" in relative:
                continue
            text = path.read_text(encoding="latin-1")
            wrapped, functions = wrap.transform(text, relative)
            self.assertEqual(text.count("\n"), wrapped.count("\n"), relative)
            skipped += [f"{relative}: {f.name} ({f.skip})" for f in functions if f.skip]
        # Only variadic functions are left unwrapped; anything else is a new shape the
        # scanner should learn.
        self.assertEqual([s for s in skipped if not s.endswith("(variadic)")], [])


if __name__ == "__main__":
    unittest.main()
