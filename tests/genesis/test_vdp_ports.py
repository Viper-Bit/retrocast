"""The VDP against Nemesis' VDP test ROM (tools/reference/genesis_vdptest.py):
122 checks of port, FIFO and DMA behaviour with values recorded on consoles.

Needs the C build (genesis_headless) and the ROM: python tests/fetch_test_roms.py
(skipped if it isn't there). PASSED is what ours passes now; it may only go up.
"""
import os
import unittest

from tests.fetch_test_roms import ROMS
from tests.games import ROOT, built
from tools.reference.genesis_vdptest import ours

BUILD = os.environ.get("RETROCAST_BUILD", os.path.join(ROOT, "build"))
RUNNER = os.path.join(BUILD, "genesis_headless" + (".exe" if os.name == "nt" else ""))
ROM = os.path.join(ROMS, "genesis", "VDPFIFOTesting.bin")
PASSED = 113  # BlastEm: 121


@built(RUNNER, "build genesis_headless first")
@unittest.skipUnless(os.path.exists(ROM), "python tests/fetch_test_roms.py first")
class TestVdpPorts(unittest.TestCase):
    def test_checks_passed(self):
        tests, passed, _ = max(ours(os.path.abspath(RUNNER), ROM, None))
        self.assertEqual(tests, 122)
        self.assertGreaterEqual(passed, PASSED)
