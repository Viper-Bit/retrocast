"""Every cartridge of a folder through a5200_altirra.py, at frames 120 and 600.

    python tools/reference/a5200_altirra_sweep.py ROMS OUT --bios 5200.rom --headless PATH

Writes OUT/<game>/ (the harness's output; a game already done is kept) and
OUT/sweep.csv, one row per game and frame.
"""
import argparse, csv, os, re, subprocess, sys
ap = argparse.ArgumentParser()
ap.add_argument("roms"); ap.add_argument("out")
ap.add_argument("--bios", required=True); ap.add_argument("--headless", required=True)
a = ap.parse_args()
HERE = os.path.dirname(os.path.abspath(__file__))
roms, out = os.path.abspath(a.roms), os.path.abspath(a.out)
snaps = os.path.join(out, "snaps.txt")
os.makedirs(out, exist_ok=True)
open(snaps, "w").write("snap 120" + chr(10) + "snap 600" + chr(10))
rows = []
for name in sorted(os.listdir(roms)):
    if not name.lower().endswith(".a52") or "[BIOS]" in name:
        continue
    d = os.path.join(out, re.sub(r"[^A-Za-z0-9]+", "_", name[:-4]).strip("_"))  # Altirra's debugger splits paths at spaces
    if not os.path.exists(os.path.join(d, "compare.csv")):
        r = subprocess.run([sys.executable, os.path.join(HERE, "a5200_altirra.py"), os.path.join(roms, name),
                            snaps, d, "--bios", a.bios, "--headless", os.path.abspath(a.headless)],
                           capture_output=True, text=True)
        if r.returncode:
            rows.append([name, "error", (r.stdout + r.stderr).strip().splitlines()[-1][:120], "", "", ""])
            print(name, "error", flush=True)
            continue
    for row in list(csv.reader(open(os.path.join(d, "compare.csv"))))[1:]:
        rows.append([name] + row)
    print(name, rows[-1][1:], flush=True)
with open(os.path.join(out, "sweep.csv"), "w", newline="") as fh:
    w = csv.writer(fh); w.writerow(["game", "frame", "ram_diff", "first", "picture", "x", "y"]); w.writerows(rows)
