"""Every cartridge of a folder through a2600_stella.py, at frames 120 and 600.

    python tools/reference/a2600_stella_sweep.py ROMS OUT --headless PATH [--stella DIR]

Writes OUT/<game>/ (the harness's output; a game already done is kept) and
OUT/sweep.csv, one row per game and frame; a game the harness could not run
gets one row with its last message.
"""
import argparse
import csv
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))

ap = argparse.ArgumentParser()
ap.add_argument("roms")
ap.add_argument("out")
ap.add_argument("--headless", required=True)
ap.add_argument("--stella")
a = ap.parse_args()
out = os.path.abspath(a.out)
os.makedirs(out, exist_ok=True)
rows = []
for name in sorted(os.listdir(a.roms)):
    if os.path.splitext(name)[1].lower() not in (".a26", ".bin"):
        continue
    d = os.path.join(out, re.sub(r"[^A-Za-z0-9]+", "_", os.path.splitext(name)[0]).strip("_"))
    if not os.path.exists(os.path.join(d, "compare.csv")):
        cmd = [sys.executable, os.path.join(HERE, "a2600_stella.py"), os.path.join(a.roms, name), d,
               "--frames", "120,600", "--headless", os.path.abspath(a.headless)]
        if a.stella:
            cmd += ["--stella", a.stella]
        try:
            r = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
            failed = r.returncode and ((r.stdout + r.stderr).strip().splitlines() or ["exit %d" % r.returncode])[-1]
        except subprocess.TimeoutExpired:
            failed = "timed out"
        if failed:
            rows.append([name, "error", "", "", failed[:160], "", "", ""])
            print(name, "error", failed[:160], flush=True)
            continue
    for row in list(csv.reader(open(os.path.join(d, "compare.csv"))))[1:]:
        rows.append([name] + row)
    print(name, rows[-1][1:], flush=True)
with open(os.path.join(out, "sweep.csv"), "w", newline="") as fh:
    w = csv.writer(fh)
    w.writerow(["game", "stella_frame", "our_frame", "ram_differ", "first_addresses", "pixels_agree", "our_top_line", "pixels_mapped"])
    w.writerows(rows)
