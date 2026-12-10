import unittest

import callcheck

IR = """
define dso_local void @fn_800E88FC(i32 noundef %row, i32 noundef %a, i32 noundef %b, i32 noundef %slot, float noundef %depth) #0 {
  ret void
}

define dso_local i32 @fn_800BE54C(ptr noundef %p, ptr noundef %c, i32 noundef %planar, float noundef %d) #0 {
  ret i32 0
}

declare void @GXSetFog(i32 noundef, float noundef, float noundef, float noundef, float noundef, i32) #1

define dso_local void @caller() #0 {
  call void @fn_800E88FC(float noundef 1.0, i32 noundef 1, i32 noundef 2, i32 noundef 3, i32 noundef 4)
  call void @fn_800E88FC(i32 noundef 1, i32 noundef 2, i32 noundef 3, i32 noundef 4, float noundef 1.0)
  %r = call i32 @fn_800BE54C(ptr noundef %x, ptr noundef %y, float noundef 1.0, i32 noundef 0)
  call void @fn_800E88FC(i32 noundef 1, i32 noundef 2)
  call void @fn_800E88FC(i16 noundef signext 1, i32 noundef 2, i32 noundef 3, i32 noundef 4, float noundef 1.0)
  call void @elsewhere(float noundef 1.0)
  call void @GXSetFog(i32 noundef 4, i32 %color, float noundef 1.0, float noundef 2.0, float noundef 3.0, float noundef 4.0)
  ret void
}
"""


class CallCheck(unittest.TestCase):
    def test_calls(self):
        found = callcheck.calls_of(IR)
        self.assertEqual([(callee, verdict) for _, callee, _, _, verdict in found],
                         [("fn_800E88FC", "converted"), ("fn_800BE54C", "converted"),
                          ("fn_800E88FC", "kept"), ("fn_800E88FC", "kept"), ("GXSetFog", "converted")])
        self.assertTrue(all(caller == "caller" for caller, *_ in found))

    def test_verdict(self):
        self.assertIsNone(callcheck.verdict(["i32", "float"], ["i32", "float"]))
        self.assertEqual(callcheck.verdict(["double", "ptr"], ["ptr", "double"]), "converted")
        self.assertEqual(callcheck.verdict(["i64"], ["ptr"]), "kept")
        self.assertEqual(callcheck.verdict(["float", "i32", "i32"], ["i32", "float"]), "converted")
        self.assertIsNone(callcheck.verdict(["ptr", "i32"], ["ptr", "..."]))


if __name__ == "__main__":
    unittest.main()
