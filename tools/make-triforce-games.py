#!/usr/bin/env python3
# TriforceStation's game list (src/core/triforce_games.inc): every Triforce set in MAME's driver
# (src/mame/sega/triforce.cpp), with its title, version, maker, year, its disc (GDT-nnnn) and its cabinet's controls.
#
#   python3 tools/make-triforce-games.py triforce.cpp > src/core/triforce_games.inc
#
# SPDX-License-Identifier: GPL-3.0-or-later
import re
import sys

BIOSES = {"triforce"}

# the cabinet's controls, by the start of the title, as Details says them (src/arcade.h, ArcadeGame), and how many play
# at once on one cabinet
CONTROLS = [
    ("F-Zero AX", "Steering wheel, pedals, paddles", 0, 1),
    ("Mario Kart", "Steering wheel, pedals", 0, 1),
    ("Virtua Striker 4", "Joystick, %d buttons", 4, 2),
    ("Virtua Striker", "Joystick, %d buttons", 3, 2),
    ("Gekitou", "Joystick, %d buttons", 3, 2),
    ("The Key Of Avalon", "Touchscreen", 0, 1),
]

# not a game to play: a firmware or update disc (Settings > Library > Hide non-games)
NON_GAME = re.compile(r"firmware|updater", re.I)


def mame_games(text):
    """The GAME lines MAME builds (not those commented out), in the driver's order."""
    line = re.compile(r'^(?:/\*[^*]*\*/)?\s*GAME\s*\(\s*([0-9?]+)\s*,\s*(\w+)\s*,\s*(\w+)\s*,\s*(\w+)\s*,[^,]*,[^,]*,'
                      r'[^,]*,\s*\w+\s*,\s*"((?:[^"\\]|\\.)*)"\s*,\s*"((?:[^"\\]|\\.)*)"', re.M)
    for m in line.finditer(text):
        yield {"year": int(m.group(1)) if m.group(1).isdigit() else 0, "name": m.group(2),
               "parent": "" if m.group(3) in ("0", "triforce") else m.group(3), "gd": m.group(4) == "triforcegd",
               "maker": m.group(5), "desc": m.group(6)}


def split_title(desc):
    """'F-Zero AX (Rev E) (GDT-0004E)' -> ('F-Zero AX', 'Rev E, GDT-0004E')"""
    m = re.match(r"^(.*?)\s*((?:\([^()]*\)\s*)+)$", desc)
    if not m or not m.group(1):
        return desc, ""
    return m.group(1), ", ".join(re.findall(r"\(([^()]*)\)", m.group(2)))


def c_quote(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: make-triforce-games.py triforce.cpp > src/core/triforce_games.inc")
    text = open(sys.argv[1], encoding="utf-8", errors="replace").read()
    rows = {}
    for g in mame_games(text):
        if g["name"] in BIOSES:
            continue
        title, version = split_title(g["desc"])
        controls, buttons, players = next(((c, b, p) for start, c, b, p in CONTROLS if title.startswith(start)),
                                          ("", 0, 0))
        rows[g["name"]] = [g["name"], g["parent"], title, version, g["maker"], g["year"],
                           "GD-ROM" if g["gd"] else "Cartridge", 1 if NON_GAME.search(title) else 0, controls, buttons,
                           players]
    print("/* TriforceStation's game list, made by tools/make-triforce-games.py from MAME's triforce.cpp: set, parent set,\n"
          " * title, version, maker, year, media, not a game (1: a firmware or update disc), its cabinet's controls,\n"
          " * buttons and players. */")
    for r in sorted(rows.values()):
        print("    {%s, %s, %s, %s, %s, %d, %s, %d, %s, %d, %d}," % (
            c_quote(r[0]), c_quote(r[1]), c_quote(r[2]), c_quote(r[3]), c_quote(r[4]), r[5], c_quote(r[6]), r[7],
            c_quote(r[8]), r[9], r[10]))


if __name__ == "__main__":
    main()
