"""tools/reference/pce_boot.py's comparison: a picture against a MAME-like snapshot of it
(each pixel 4 wide, a border, shifted lines, slightly different colours)."""
import os
import sys
import unittest

from tests.games import ROOT

sys.path.insert(0, os.path.join(ROOT, "tools", "reference"))

try:
    import numpy as np
    from pce_boot import compare
except ImportError:  # numpy is only needed for the sweep
    np = None


@unittest.skipUnless(np is not None, "numpy")
class TestCompare(unittest.TestCase):
    def picture(self):
        rng = np.random.default_rng(1)
        return rng.integers(0, 8, (242, 256, 3)).astype(np.uint8) * 36

    def test_found_and_matched(self):
        ours = self.picture()
        mame = np.zeros((242, 1088, 3), np.uint8)
        mame[:239, 32:32 + 1024] = np.repeat(ours[3:], 4, axis=1) + 2  # 3 lines up, colours off by 2
        match, diff, k, x, dy, lit = compare(ours, mame)
        self.assertEqual((k, x, dy), (4, 32, 3))
        self.assertEqual(match, 1.0)
        self.assertLess(diff, 3)
        self.assertEqual(lit, 1.0)

    def test_display_wider_than_snapshot(self):
        ours = np.tile(self.picture(), (1, 2, 1))[:, :368]
        mame = np.zeros((242, 1088, 3), np.uint8)
        mame[:, 32:] = np.repeat(ours[:, :352], 3, axis=1)
        match, _, k, x, dy, _ = compare(ours, mame)
        self.assertEqual((match, k, x, dy), (1.0, 3, 32, 0))

    def test_other_picture(self):
        mame = np.zeros((242, 1088, 3), np.uint8)
        match, *_ = compare(self.picture(), mame)
        self.assertLess(match, 0.2)

    def test_blank_is_no_match(self):
        """A black picture against one with a small light: most pixels match, no lit one does."""
        mame = np.zeros((242, 1088, 3), np.uint8)
        mame[100:110] = 200
        match, *_, lit = compare(np.zeros((242, 256, 3), np.uint8), mame)
        self.assertGreater(match, 0.95)
        self.assertEqual(lit, 0.0)


if __name__ == "__main__":
    unittest.main()
