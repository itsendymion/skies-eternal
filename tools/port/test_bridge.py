"""Tests for the SDK bridge generator (python3 -m unittest discover -s tools/port)."""

import unittest

import bridge as b


class UnrestrictTest(unittest.TestCase):
    def test_macos_and_glibc_spellings_agree(self):
        # macOS's stdio.h declares sprintf with `restrict`; glibc's hides it.
        self.assertEqual(b.unrestrict("char *restrict"), "char *")
        self.assertEqual(b.unrestrict("const char *__restrict"), "const char *")
        self.assertEqual(b.unrestrict("int (char *restrict, const char *restrict, ...)"),
                         "int (char *, const char *, ...)")

    def test_other_types_are_unchanged(self):
        self.assertEqual(b.unrestrict("const void *"), "const void *")
        self.assertEqual(b.unrestrict("unrestricted_t"), "unrestricted_t")


if __name__ == "__main__":
    unittest.main()
