#!/usr/bin/env python3
# SystemStation's game list (src/core/system246_games.inc): every Namco System 246, 256 and Super System 256 game that
# PCSX2X6 knows (its bin/resources/GameIndex.yaml: title, board, media, the cabinet's kind of controls), with the maker
# and year from the list of games at the top of MAME's driver (src/mame/namco/namcops2.cpp), matched by the NM number.
#
#   python3 tools/make-system246-games.py GameIndex.yaml namcops2.cpp > src/core/system246_games.inc
#
# SPDX-License-Identifier: GPL-3.0-or-later
import re
import sys

BOARDS = {"System246": "System 246", "System256": "System 256", "System SUPER256": "Super System 256"}

# GameIndex.yaml's kinds: the cabinet's controls, as Details says them
CONTROLS = {
    "button": "Joystick and buttons",
    "driving": "Steering wheel and pedals",
    "lightgun": "Light guns",
    "touchscreen": "Touchscreen",
    "twinstick": "Twin sticks",
    "drum": "Taiko drums",
}

# a line of MAME's list: "...  DVD          NM00004   TEF1 Ver.A             Namco 2001      a note"
MAME_LINE = re.compile(r"[\s*](NM\d{5})\??\s+\S+(?: \S+)*\s{2,}(\S+(?: \S+)*) (\d{4})(?:\s|$)")


def index_games(text):
    for m in re.finditer(r"^(NM\d{5}): *\n((?:[ \t]+.*\n|\n)*)", text, re.M):
        yield m.group(1), dict(re.findall(r"^  (\w+): *(.*?) *$", m.group(2), re.M))


def mame_makers(text):
    """{NM number: (maker, year)}, the first of a game's releases."""
    out = {}
    for line in text.split("Unused NM000xx numbers")[0].splitlines():
        m = MAME_LINE.search(line)
        if m:
            out.setdefault(m.group(1), (m.group(2).strip().replace("/", " / "), int(m.group(3))))
    return out


def c_quote(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: make-system246-games.py GameIndex.yaml namcops2.cpp > src/core/system246_games.inc")
    index = open(sys.argv[1], encoding="utf-8").read()
    makers = mame_makers(open(sys.argv[2], encoding="utf-8", errors="replace").read())
    print("/* SystemStation's game list, made by tools/make-system246-games.py from PCSX2X6's GameIndex.yaml and MAME's\n"
          " * namcops2.cpp: NM number, title, board, media, the cabinet's controls, maker, year (0: not known). */")
    for number, f in sorted(index_games(index)):
        maker, year = makers.get(number, ("", 0))
        print("    {" + ", ".join([c_quote(number), c_quote(f["name"]), c_quote(BOARDS[f["region"]]), c_quote(f["media"]),
                                   c_quote(CONTROLS[f["input"]]), c_quote(maker), str(year)]) + "},")


if __name__ == "__main__":
    main()
