"""The Stella harness's picture score: a palette difference is not a wrong picture."""
import os
import sys
import tempfile
import unittest

from tests.games import ROOT

sys.path.insert(0, os.path.join(ROOT, "tools", "reference"))

try:
    import numpy  # noqa: F401
    from PIL import Image
except ImportError:
    Image = None


@unittest.skipIf(Image is None, "needs numpy and Pillow")
class TestAgree(unittest.TestCase):
    def test_palette_vs_picture(self):
        from a2600_stella import agree
        with tempfile.TemporaryDirectory() as d:
            ours = Image.new("RGB", (160, 220), (0, 0, 0))
            ours.paste((200, 0, 0), (0, 20, 80, 120))   # Stella's top is our line 10
            theirs = Image.new("RGB", (320, 200), (7, 7, 7))
            theirs.paste((180, 0, 0), (0, 10, 160, 110))
            ours.save(os.path.join(d, "o.ppm"))
            theirs.save(os.path.join(d, "t.png"))
            exact, mapped, line = agree(os.path.join(d, "o.ppm"), os.path.join(d, "t.png"))
            self.assertEqual((exact, mapped, line), (0.0, 1.0, 10))
            theirs.paste((0, 0, 255), (160, 10, 320, 110))  # a shape that isn't in ours
            theirs.save(os.path.join(d, "t.png"))
            self.assertAlmostEqual(agree(os.path.join(d, "o.ppm"), os.path.join(d, "t.png"))[1], 0.75)


if __name__ == "__main__":
    unittest.main()
