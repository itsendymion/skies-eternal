import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from floatcast import conversions  # noqa: E402


class ConversionsTest(unittest.TestCase):
    def test_finds_unsigned_word_conversions_by_function(self):
        ir = "\n".join([
            "define dso_local i32 @blink(float noundef %x) #0 {",
            "  %1 = fptoui float %x to i32",
            "  %2 = fptosi float %x to i32",
            "  %3 = fptoui float %x to i16",
            "}",
            "define internal i64 @wide(double %d) {",
            "  %r = fptoui double %d to i64",
            "}",
        ])
        self.assertEqual(conversions(ir), [("blink", "i32"), ("wide", "i64")])


if __name__ == "__main__":
    unittest.main()
