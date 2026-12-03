"""One Atari 5200 game in MAME's a5200 and in ours, driven by the same input
script, compared at the script's snap frames.

    python tools/reference/a5200_mame.py GAME.a52 SCRIPT OUT --bios 5200.rom --headless PATH --mame DIR

SCRIPT: player 1's input (atari5200_headless --script: "FRAME LENGTH INPUT
[VALUE]" lines and "snap F ..."). OUT gets ours/, mame/ (the snapshots),
sheet_NNNNN.png (ours left, MAME right) and compare.csv: per snap the share
of pixels within 12 of MAME's per channel, the same among pixels not black in
both, the mean difference and the offset of MAME's picture (x, y) that fits
best (MAME's snapshot is 335 x 239 to our 336 x 224). MAME runs in OUT, with
the BIOS as OUT/rom/a5200.zip, so it writes nothing anywhere else. MAME
runs the game from its software list (found by CRC in hash/a5200.xml, the
cartridge as OUT/rom/a5200/NAME.zip): given a bare file it guesses the
board, and guesses a 16 KB two-chip board wrong.
"""
import argparse
import csv
import glob
import os
import shutil
import subprocess
import xml.etree.ElementTree as ET
import zipfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
TOLERANCE = 12


def compare(ours, mame):
    """(match, lit, mean, x, y): MAME's picture shifted by (x, y) as best it fits
    ours, pixel for pixel; lit: the match over the pixels not black in both."""
    import numpy as np
    o, m = ours.astype(np.int16), mame.astype(np.int16)
    h, w = min(o.shape[0], m.shape[0]) - 24, min(o.shape[1], m.shape[1]) - 16
    best = None
    for dy in range(-12, 13):
        for dx in range(-8, 9):
            a = o[12:12 + h, 8:8 + w]
            b = m[12 + dy:12 + dy + h, 8 + dx:8 + dx + w]
            if b.shape != a.shape:
                continue
            d = np.abs(a - b).mean()
            if best is None or d < best[0]:
                best = (d, dx, dy, a, b)
    d, dx, dy, a, b = best
    diff = np.abs(a - b)
    same = diff.max(2) <= TOLERANCE
    lit = np.maximum(a, b).max(2) > TOLERANCE
    return float(same.mean()), float(same[lit].mean()) if lit.any() else 1.0, float(d), dx, dy


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("game")
    ap.add_argument("script")
    ap.add_argument("out")
    ap.add_argument("--bios", required=True)
    ap.add_argument("--headless", required=True)
    ap.add_argument("--mame", required=True)
    a = ap.parse_args()
    import numpy as np
    from PIL import Image

    out = os.path.abspath(a.out)
    script = os.path.abspath(a.script)
    ours, mame, rom = (os.path.join(out, d) for d in ("ours", "mame", "rom"))
    for d in (ours, mame, rom):
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
    with zipfile.ZipFile(os.path.join(rom, "a5200.zip"), "w") as z:
        z.write(a.bios, "5200.rom")
    data = open(a.game, "rb").read()
    crc = "%08x" % zlib.crc32(data)
    name = rom_file = None
    for sw in ET.parse(os.path.join(a.mame, "hash", "a5200.xml")).getroot().iter("software"):
        for r in sw.iter("rom"):
            if r.get("crc") == crc:
                name, rom_file = sw.get("name"), r.get("name")
    if not name:
        raise SystemExit("not in MAME's a5200 software list (CRC %s)" % crc)
    os.makedirs(os.path.join(rom, "a5200"))
    with zipfile.ZipFile(os.path.join(rom, "a5200", name + ".zip"), "w") as z:
        z.writestr(rom_file, data)
    snaps = []
    for line in open(script):
        w = line.split("#")[0].split()
        if w[:1] == ["snap"]:
            snaps += [int(f) for f in w[1:]]
    if not snaps:
        raise SystemExit("the script has no snap line")

    r = subprocess.run([a.headless, a.bios, a.game, str(max(snaps)), "--script", script, "--snaps", ours],
                       capture_output=True, text=True)
    if r.returncode:
        raise SystemExit("ours: " + r.stdout + r.stderr)
    exe = os.path.join(a.mame, "mame.exe" if os.name == "nt" else "mame")
    subprocess.run([exe, "a5200", name, "-rompath", rom, "-hashpath", os.path.join(a.mame, "hash"), "-snapshot_directory", mame,
                    "-autoboot_script", os.path.join(HERE, "a5200_mame.lua"), "-video", "none", "-sound", "none",
                    "-nothrottle", "-skip_gameinfo"], cwd=out, env={**os.environ, "A5200_SCRIPT": script},
                   capture_output=True, text=True, timeout=600)

    rows = []
    for f in sorted(set(snaps)):
        mine = os.path.join(ours, "%05d.ppm" % f)
        theirs = glob.glob(os.path.join(mame, "**", "%05d.png" % f), recursive=True)
        if not os.path.exists(mine) or not theirs:
            rows.append([f, "missing: " + ("ours " if not os.path.exists(mine) else "") + ("mame" if not theirs else "")])
            continue
        o, m = Image.open(mine).convert("RGB"), Image.open(theirs[0]).convert("RGB")
        match, lit, mean, x, y = compare(np.asarray(o), np.asarray(m))
        rows.append([f, "%.3f" % match, "%.3f" % lit, "%.1f" % mean, x, y])
        h = max(o.height * 2, m.height)
        sheet = Image.new("RGB", (o.width * 2 + 8 + m.width, h))
        sheet.paste(o.resize((o.width * 2, o.height * 2), Image.NEAREST), (0, 0))
        sheet.paste(m, (o.width * 2 + 8, 0))
        sheet.save(os.path.join(out, "sheet_%05d.png" % f))
    with open(os.path.join(out, "compare.csv"), "w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["frame", "match", "lit", "mean", "x", "y"])
        w.writerows(rows)
    for r in rows:
        print(*r)


if __name__ == "__main__":
    main()
