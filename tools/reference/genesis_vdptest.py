"""Nemesis' VDP test ROM (VDPFIFOTesting.bin, tests/fetch_test_roms.py) in ours
and, with --core, in BlastEm: 122 checks of VDP port behaviour whose expected
values were recorded on consoles. The ROM shows results a page at a time and
waits for Start; this presses Start every PAGE frames and reads its counters
($FFFF00 tests + 1, $FFFF08 passed, $FFFF0A failed) before each press.
  genesis_vdptest.py [--headless EXE] [--core blastem_libretro.dll] [--out DIR]
With --out, each page's picture is kept (ours, and BlastEm's) to see which
check failed: green values match, red ones don't."""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", ".."))
from tests.fetch_test_roms import fetch_vdp_test  # noqa: E402

PAGE, PAGES = 300, 24  # frames a page is shown; pages run (22 in a pass, one spare for a slow run)


def counters(ram):
    tests, passed, failed = (struct.unpack(">H", ram[o:o + 2])[0] for o in (0xFF00, 0xFF08, 0xFF0A))
    return tests - 1, passed, failed


def ours(exe, rom, out):
    """(tests, passed, failed) at the end of each page."""
    tmp = tempfile.mkdtemp()
    log = os.path.join(tmp, "ram.log")
    args = [exe, rom, "--frames", str(PAGE * PAGES)] + sum((["--press", "%d:8" % (PAGE * k)] for k in range(1, PAGES)), [])
    subprocess.run(args, env=dict(os.environ, GEN_RAM=log), capture_output=True, check=True)
    rows = []
    with open(log, "rb") as f:
        for k in range(1, PAGES + 1):
            f.seek((PAGE * k - 2) * 0x10000)
            rows.append(counters(f.read(0x10000)))
    shutil.rmtree(tmp)
    if out:  # a picture per page: run again to each page's end (cheap next to the checks)
        for k in range(1, PAGES + 1):
            subprocess.run([exe, rom, "--frames", str(PAGE * k - 1), "--ppm", os.path.join(out, "ours-%02d.ppm" % k)] +
                           sum((["--press", "%d:8" % (PAGE * j)] for j in range(1, k)), []), capture_output=True, check=True)
    return rows


def blastem(core, rom, out):
    sys.path.insert(0, HERE)
    from genesis_blastem import build
    exe = build(core)
    tmp = tempfile.mkdtemp()
    frames = [PAGE * k - 1 for k in range(1, PAGES + 1)]  # libretro_dump numbers frames from 1
    subprocess.run([exe, core, rom, ",".join(map(str, frames)), tmp, "--swap16"] +
                   sum((["--press", str(PAGE * k)] for k in range(1, PAGES)), []), capture_output=True, check=True)
    rows = []
    for k, n in enumerate(frames, 1):
        with open(os.path.join(tmp, "%05d.ram" % n), "rb") as f:
            rows.append(counters(f.read()))
        if out:
            shutil.copy(os.path.join(tmp, "%05d.ppm" % n), os.path.join(out, "blastem-%02d.ppm" % k))
    shutil.rmtree(tmp)
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--headless", default=os.path.join(HERE, "..", "..", "build", "genesis_headless.exe" if os.name == "nt" else "genesis_headless"))
    ap.add_argument("--core")
    ap.add_argument("--out")
    a = ap.parse_args()
    rom = fetch_vdp_test()
    if a.out:
        os.makedirs(a.out, exist_ok=True)
    runs = [("ours", ours(os.path.abspath(a.headless), rom, a.out))]
    if a.core:
        runs.append(("BlastEm", blastem(a.core, rom, a.out)))
    print("page  " + "  ".join("%-18s" % name for name, _ in runs))
    for k in range(PAGES):
        cells = []
        for _, rows in runs:
            t, p, f = rows[k]
            prev = rows[k - 1] if k else (0, 0, 0)
            cells.append("%3d/%-3d (+%d/%d)" % (p, t, p - prev[1], t - prev[0]))
        print("%4d  " % (k + 1) + "  ".join("%-18s" % c for c in cells))
    for name, rows in runs:
        t, p, f = max(rows)  # the last page before the ROM starts again
        print("%s: %d of %d passed" % (name, p, t))


if __name__ == "__main__":
    main()
