"""Tests for randorder.py: two draws from the random chain in one statement."""

import unittest

import randorder


class RandOrderTest(unittest.TestCase):
    def test_two_draws_in_one_comparison(self):
        src = {"a.c": "int f(void) {\n    return 1 + game_rand() % 3 >= 2 + game_rand() % 3;\n}\n"}
        self.assertEqual(len(randorder.find(src)), 1)

    def test_one_draw_per_statement(self):
        src = {"a.c": "int f(void) {\n    int a = game_rand();\n    int b = game_rand();\n    return a < b;\n}\n"}
        self.assertEqual(randorder.find(src), [])

    def test_a_wrapper_reaches_the_chain(self):
        src = {"a.c": "int roll(int n) {\n    return game_rand() % n;\n}\n"
                      "void g(void) {\n    place(roll(4), roll(8));\n}\n"}
        hits = randorder.find(src)
        self.assertEqual(len(hits), 1)
        self.assertEqual(hits[0][1], ["roll", "roll"])


if __name__ == "__main__":
    unittest.main()
