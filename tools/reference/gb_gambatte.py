"""Gambatte's hardware tests (about 3,500 ROMs in the c-sp/game-boy-test-roms
collection, tests/fetch_test_roms.py) through gb_headless. A ROM's name gives
what a DMG (dmg08) or Color (cgb04c) showed on hardware after 15 frames:
"name_dmg08_cgb04c_out1F", "name_dmg08_out0_cgb04c_out1", "name_out3" (Color
only). The digits are drawn left to right from the top-left corner in 8x8
black-on-white glyphs (testrunner.cpp in gambatte-core). The _outaudio and
PNG tests are not run here.
  gb_gambatte.py [--headless EXE] [--jobs N] [--only SUBSTRING] [--fails FILE]
Prints the pass count per model and per folder; --fails writes the failures."""
import argparse
import os
import subprocess
import sys
import tempfile
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", ".."))
from tests.fetch_test_roms import fetch_gb_test_roms  # noqa: E402

# The 16 hex digits as testrunner.cpp draws them: a row a byte, bit 7 the left pixel.
GLYPHS = {
    "0": (0x00, 0x7F, 0x41, 0x41, 0x41, 0x41, 0x41, 0x7F), "1": (0x00, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08),
    "2": (0x00, 0x7F, 0x01, 0x01, 0x7F, 0x40, 0x40, 0x7F), "3": (0x00, 0x7F, 0x01, 0x01, 0x3F, 0x01, 0x01, 0x7F),
    "4": (0x00, 0x41, 0x41, 0x41, 0x7F, 0x01, 0x01, 0x01), "5": (0x00, 0x7F, 0x40, 0x40, 0x7E, 0x01, 0x01, 0x7E),
    "6": (0x00, 0x7F, 0x40, 0x40, 0x7F, 0x41, 0x41, 0x7F), "7": (0x00, 0x7F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10),
    "8": (0x00, 0x3E, 0x41, 0x41, 0x3E, 0x41, 0x41, 0x3E), "9": (0x00, 0x7F, 0x41, 0x41, 0x7F, 0x01, 0x01, 0x7F),
    "A": (0x00, 0x08, 0x22, 0x41, 0x7F, 0x41, 0x41, 0x41), "B": (0x00, 0x7E, 0x41, 0x41, 0x7E, 0x41, 0x41, 0x7E),
    "C": (0x00, 0x3E, 0x41, 0x40, 0x40, 0x40, 0x41, 0x3E), "D": (0x00, 0x7E, 0x41, 0x41, 0x41, 0x41, 0x41, 0x7E),
    "E": (0x00, 0x7F, 0x40, 0x40, 0x7F, 0x40, 0x40, 0x7F), "F": (0x00, 0x7F, 0x40, 0x40, 0x7F, 0x40, 0x40, 0x40),
}
MODELS = {"dmg08": "dmg", "cgb04c": "cgb"}  # CGB-CPU-04: CPU CGB C


def expected(name):
    """[(model, digits)] a ROM's name asks for, as testrunner.cpp reads it."""
    s = os.path.splitext(name)[0]

    def digits(tag):
        rest = s[s.index(tag) + len(tag):]
        if rest.startswith("audio"):  # a sound test ("a" would read as a digit)
            return ""
        out = ""
        for c in rest:
            if c.upper() not in GLYPHS:
                break
            out += c.upper()
        return out
    if "dmg08_cgb04c_out" in s:
        d = digits("dmg08_cgb04c_out")
        return [("cgb04c", d), ("dmg08", d)] if d else []
    out = []
    if "dmg08_out" in s:
        out.append(("dmg08", digits("dmg08_out")))
        if "cgb04c_out" in s:
            out.append(("cgb04c", digits("cgb04c_out")))
    elif "_out" in s:
        out.append(("cgb04c", digits("_out")))
    return [(m, d) for m, d in out if d]


def shows(ppm, digits):
    """Whether the picture shows the digits: white is every channel 0xF8 or
    more, black every channel under 8 (testrunner.cpp masks with 0xF8F8F8)."""
    with open(ppm, "rb") as f:
        data = f.read().split(b"\n", 3)[3]
    for i, c in enumerate(digits):
        for y in range(8):
            for x in range(8):
                p = ((y * 160) + i * 8 + x) * 3
                r, g, b = data[p], data[p + 1], data[p + 2]
                black = GLYPHS[c][y] & (0x80 >> x)
                if black and max(r, g, b) >= 8 or not black and min(r, g, b) < 0xF8:
                    return False
    return True


def run(exe, rom, model, digits):
    with tempfile.TemporaryDirectory() as tmp:
        ppm = os.path.join(tmp, "f.ppm")
        subprocess.run([exe, rom, "--frames", "15", "--exact", "--ppm", ppm, "--model", MODELS[model]],
                       capture_output=True, timeout=60)
        return os.path.exists(ppm) and shows(ppm, digits)


def cases(base, only=None):
    out = []
    for d, _, files in os.walk(os.path.join(base, "gambatte")):
        for f in sorted(files):
            if f.endswith((".gb", ".gbc")) and (not only or only in f):
                rel = os.path.relpath(os.path.join(d, f), base).replace(os.sep, "/")
                out += [(rel, m, digits) for m, digits in expected(f)]
    return sorted(out)


def results(exe, base, only=None, jobs=8):
    """{(rom, model): passed}"""
    todo = cases(base, only)
    with ThreadPoolExecutor(jobs) as ex:
        got = ex.map(lambda c: run(exe, os.path.join(base, c[0]), c[1], c[2]), todo)
        return {(c[0], c[1]): ok for c, ok in zip(todo, got)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--headless", default=os.path.join(HERE, "..", "..", "build", "gb_headless.exe" if os.name == "nt" else "gb_headless"))
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--only")
    ap.add_argument("--fails")
    a = ap.parse_args()
    res = results(os.path.abspath(a.headless), fetch_gb_test_roms(), a.only, a.jobs)
    for model in MODELS:
        n = [ok for (_, m), ok in res.items() if m == model]
        print("%s: %d of %d passed" % (model, sum(n), len(n)))
    total, passed = Counter(), Counter()
    for (rom, _), ok in res.items():
        folder = rom.split("/")[1]
        total[folder] += 1
        passed[folder] += ok
    for folder in sorted(total, key=lambda f: passed[f] - total[f]):
        if passed[folder] < total[folder]:
            print("  %-24s %4d of %4d" % (folder, passed[folder], total[folder]))
    if a.fails:
        with open(a.fails, "w") as f:
            for (rom, m), ok in sorted(res.items()):
                if not ok:
                    f.write("%s %s\n" % (rom, m))


if __name__ == "__main__":
    main()
