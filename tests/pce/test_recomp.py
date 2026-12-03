"""The HuC6280 recompiler against the interpreter, in lockstep: a HuCard of
random instructions made at build time (systems/pce/tests/random_rom.c)."""
import os
import re
import subprocess
import tempfile
import unittest
import zlib

from tests.games import ROOT, built

BUILD = os.environ.get("RETROCAST_BUILD", os.path.join(ROOT, "build"))
EXE = ".exe" if os.name == "nt" else ""
RUNNER = os.path.join(BUILD, "pcetest_random_headless" + EXE)
ROM = os.path.join(BUILD, "gen", "pcetest_random.pce")


@built(RUNNER, "build with SYSTEMS=pce and TESTS=ON first")
class TestRecompiledRandom(unittest.TestCase):
    def test_lockstep(self):
        r = subprocess.run([RUNNER, ROM, "300", "-", "--diff", "--coverage"], capture_output=True, text=True, timeout=180)
        self.assertIn("diff: 300 frames, no difference", r.stdout, r.stdout + r.stderr)
        share = float(re.search(r"coverage: ([\d.]+)%", r.stdout).group(1))
        self.assertGreater(share, 99.9, r.stdout)

    def test_embedded(self):
        """The ROM the program embeds (EMBED_ROM) is the file."""
        r = subprocess.run([RUNNER, "-", "300", "-", "--diff"], capture_output=True, text=True, timeout=180)
        self.assertIn("diff: 300 frames, no difference", r.stdout, r.stdout + r.stderr)
        # a picture each, the same
        with tempfile.TemporaryDirectory() as d:
            pictures = []
            for rom in (ROM, "-"):
                path = os.path.join(d, "p.ppm")
                subprocess.run([RUNNER, rom, "60", path], check=True, capture_output=True, timeout=180)
                with open(path, "rb") as f:
                    pictures.append(f.read())
            self.assertEqual(pictures[0], pictures[1])

    def test_state(self):
        """Saved, loaded and run on: into the interpreter, the same machine and
        back; then states that must be refused."""
        with tempfile.TemporaryDirectory() as d:
            state = os.path.join(d, "a.state")

            def load(data, rom=ROM):
                path = os.path.join(d, "b.state")
                with open(path, "wb") as f:
                    f.write(data)
                r = subprocess.run([RUNNER, rom, "1", "-", "--load", path], capture_output=True, text=True, timeout=180)
                return r.returncode, r.stdout

            r = subprocess.run([RUNNER, ROM, "100", "-", "--state", state], capture_output=True, text=True, timeout=180)
            self.assertIn("state: the same after 120 frames, 3 loads", r.stdout, r.stdout + r.stderr)
            self.assertEqual(os.listdir(d), ["a.state"])  # no temporary file left
            with open(state, "rb") as f:
                data = f.read()
            self.assertEqual(load(data)[0], 0)
            middle = len(data) // 2
            for bad, why in ((b"", "not a PC Engine state"), (b"X" + data[1:], "not a PC Engine state"),
                             (data[:8] + b"\1" + data[9:], "another version"), (data[:-1], "damaged"), (data + b"x", "damaged"),
                             (data[:middle] + bytes([data[middle] ^ 1]) + data[middle + 1:], "damaged")):
                code, out = load(bad)
                self.assertEqual(code, 1, why)
                self.assertIn(why, out)
            # the checksum right, a field out of range (the CPU's fast flag, the first byte after mpr_latch and t)
            fields = bytearray(data[20:])
            fields[17] = 9
            code, out = load(data[:16] + zlib.crc32(fields).to_bytes(4, "little") + fields)
            self.assertEqual(code, 1, out)
            self.assertIn("damaged", out)
            with open(ROM, "rb") as f:
                rom = bytearray(f.read())
            rom[-1] ^= 1
            other = os.path.join(d, "other.pce")
            with open(other, "wb") as f:
                f.write(rom)
            code, out = load(data, other)
            self.assertEqual(code, 1, out)
            self.assertIn("another game", out)


if __name__ == "__main__":
    unittest.main()
