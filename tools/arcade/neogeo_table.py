"""Generate the Neo Geo compiled C game table from a pinned MAME snk/neogeo.cpp."""

from pathlib import Path

from mame_table import main

TABLE = Path(__file__).resolve().parents[2] / "systems" / "neogeo" / "runtime" / "games.c"

if __name__ == "__main__":
    main("neogeo", "neogeo.cpp", TABLE)
