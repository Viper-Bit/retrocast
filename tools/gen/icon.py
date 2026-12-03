"""The retrocast icon's pictures, from its sources in core/frontend/icon/.

    python tools/gen/icon.py [--browser PATH]

retrocast.svg is the icon; the 16-pixel one is drawn by hand below (GRID),
since the vector one blurs at that size. Writes, beside them:
  retrocast.ico      16 (GRID), 32, 48, 64, 256: the Windows programs (retrocast.rc)
  retrocast-64.png   the window's icon (embedded by CMakeLists.txt)
  retrocast-256.png  the README and the site
The SVG is drawn by a headless Chrome or Edge (--browser, or found); Pillow
makes the rest.
"""
import argparse
import os
import shutil
import subprocess
import tempfile
import time

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DIR = os.path.join(ROOT, "core", "frontend", "icon")

# 16 x 16: "." the tile, "#" navy, "o" red, " " transparent (the tile's corners)
GRID = [
    " .............. ",
    "................",
    "..###......###..",
    "..#..........#..",
    "..#..........#..",
    "..#.......oo.#..",
    "..#..#....oo.#..",
    ".#..###.......#.",
    ".#...#..oo....#.",
    "..#.....oo...#..",
    "..#..........#..",
    "..##.######.##..",
    "...###....###...",
    "................",
    "................",
    " .............. ",
]
COLOURS = {".": (0xfb, 0xf3, 0xe4, 255), "#": (0x25, 0x1b, 0x78, 255), "o": (0xf3, 0x41, 0x24, 255), " ": (0, 0, 0, 0)}

BROWSERS = [
    r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
    r"C:\Program Files\Google\Chrome\Application\chrome.exe",
    "google-chrome", "chromium", "chromium-browser", "microsoft-edge",
]


def grid16():
    assert len(GRID) == 16 and all(len(r) == 16 for r in GRID)
    im = Image.new("RGBA", (16, 16))
    im.putdata([COLOURS[c] for row in GRID for c in row])
    return im


def render(browser, svg, size):
    """The SVG at size x size, transparent around it, through a headless browser."""
    with tempfile.TemporaryDirectory() as tmp:
        page = os.path.join(tmp, "icon.html")
        with open(page, "w", encoding="utf-8") as f:
            f.write(f'<html><body style="margin:0"><img src="file:///{svg.replace(os.sep, "/")}" '
                    f'width="{size}" height="{size}" style="display:block"></body></html>')
        shot = os.path.join(tmp, "shot.png")
        subprocess.run([browser, "--headless=new", "--disable-gpu", "--hide-scrollbars",
                        "--default-background-color=00000000", f"--user-data-dir={os.path.join(tmp, 'p')}",
                        f"--window-size={size},{size}", f"--screenshot={shot}", "file:///" + page.replace(os.sep, "/")],
                       check=True, capture_output=True, timeout=60)
        for _ in range(100):  # Edge on Windows returns before it writes the picture
            if os.path.exists(shot) and os.path.getsize(shot):
                time.sleep(0.5)
                break
            time.sleep(0.2)
        im = Image.open(shot).convert("RGBA").crop((0, 0, size, size))
    assert im.getpixel((size // 2, size // 2))[3] == 255 and im.getpixel((0, 0))[3] == 0, "the browser drew no icon"
    return im


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--browser")
    a = ap.parse_args()
    browser = a.browser or next((b for b in BROWSERS if shutil.which(b) or os.path.exists(b)), None)
    if not browser:
        raise SystemExit("no Chrome or Edge found: pass --browser PATH")
    big = render(browser, os.path.join(DIR, "retrocast.svg"), 256)
    sizes = {s: big.resize((s, s), Image.LANCZOS) for s in (32, 48, 64)}
    sizes[16], sizes[256] = grid16(), big
    sizes[64].save(os.path.join(DIR, "retrocast-64.png"))
    big.save(os.path.join(DIR, "retrocast-256.png"))
    big.save(os.path.join(DIR, "retrocast.ico"), sizes=[(s, s) for s in sorted(sizes)],
             append_images=[sizes[s] for s in sorted(sizes) if s != 256])
    ico = Image.open(os.path.join(DIR, "retrocast.ico"))
    assert sorted(ico.info["sizes"]) == [(s, s) for s in sorted(sizes)], ico.info["sizes"]
    ico.size = (16, 16)
    assert ico.convert("RGBA").tobytes() == grid16().tobytes(), "the 16-pixel icon is not GRID"
    print("wrote", ", ".join(sorted(os.listdir(DIR))))


if __name__ == "__main__":
    main()
